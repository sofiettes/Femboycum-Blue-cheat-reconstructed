//! Own only the server started for this launch;never terminate processes by filename.
use std::os::windows::{io::AsRawHandle, process::CommandExt};
use std::{
    fs::{self, OpenOptions},
    io::Write,
    net::{TcpListener, TcpStream},
    path::PathBuf,
    process::{Child, Command, Stdio},
    sync::{
        atomic::{AtomicBool, AtomicU64, Ordering},
        Arc, Mutex, OnceLock,
    },
    thread,
    time::{Duration, Instant},
};
use windows_sys::Win32::{
    Foundation::{CloseHandle, GetLastError, INVALID_HANDLE_VALUE},
    System::{
        Diagnostics::ToolHelp::{
            CreateToolhelp32Snapshot, Process32FirstW, Process32NextW, PROCESSENTRY32W,
            TH32CS_SNAPPROCESS,
        },
        JobObjects::{
            AssignProcessToJobObject, CreateJobObjectW, JobObjectExtendedLimitInformation,
            SetInformationJobObject, JOBOBJECT_EXTENDED_LIMIT_INFORMATION,
            JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE,
        },
        Threading::{CreateEventW, SetEvent},
    },
};

struct Handle(windows_sys::Win32::Foundation::HANDLE);
// Kernel event/job handles support use from the guardian and the command thread.
unsafe impl Send for Handle {}
unsafe impl Sync for Handle {}
impl Drop for Handle {
    fn drop(&mut self) {
        unsafe {
            CloseHandle(self.0);
        }
    }
}
struct Control {
    id: u64,
    cancel: AtomicBool,
    event: Handle,
}
struct Session {
    control: Arc<Control>,
    worker: Option<thread::JoinHandle<()>>,
}
static ACTIVE: OnceLock<Mutex<Option<Session>>> = OnceLock::new();
static NEXT: AtomicU64 = AtomicU64::new(1);
fn active() -> &'static Mutex<Option<Session>> {
    ACTIVE.get_or_init(|| Mutex::new(None))
}

pub struct Options {
    pub server: PathBuf,
    pub injector: PathBuf,
    pub directory: PathBuf,
    pub cloud: PathBuf,
    pub injector_choice: i32,
    pub game_directory: Option<PathBuf>,
    pub config_id: Option<i32>,
    pub game_name: String,
    pub ports: [u16; 2],
    pub startup_timeout: Duration,
}
pub fn is_active() -> bool {
    active().lock().map(|s| s.is_some()).unwrap_or(false)
}
pub fn stop() -> Result<(), String> {
    let session = active().lock().map_err(|_| "lifecycle lock failed")?.take();
    if let Some(mut session) = session {
        session.control.cancel.store(true, Ordering::Release);
        unsafe {
            SetEvent(session.control.event.0);
        }
        if let Some(worker) = session.worker.take() {
            worker.join().map_err(|_| "server guardian failed")?;
        }
    }
    Ok(())
}
fn log(directory: &std::path::Path, message: &str) {
    if let Ok(mut file) = OpenOptions::new()
        .create(true)
        .append(true)
        .open(directory.join("logs/launcher.log"))
    {
        let _ = writeln!(file, "{message}");
    }
}
pub fn start(
    options: Options,
    finished: impl FnOnce(Result<(), String>) + Send + 'static,
) -> Result<(), String> {
    let mut guard = active().lock().map_err(|_| "lifecycle lock failed")?;
    if guard.is_some() {
        return Err("A game session is already running through this launcher.".into());
    }
    for path in [&options.server, &options.injector] {
        if !path.is_file() {
            return Err(format!("Missing {}", path.display()));
        }
    }
    // Never stop or take over a manually started server.
    for port in options.ports {
        TcpListener::bind(("127.0.0.1", port)).map_err(|_| {
            format!("Port {port} is in use. Close the manually started server before launching.")
        })?;
    }
    fs::create_dir_all(options.directory.join("logs")).map_err(|e| e.to_string())?;
    let id = NEXT.fetch_add(1, Ordering::Relaxed);
    let event_name = format!(
        "Local\\Neverlose-{}-{}-{id}",
        std::process::id(),
        std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap_or_default()
            .as_nanos()
    );
    let wide: Vec<u16> = event_name.encode_utf16().chain(Some(0)).collect();
    let event = unsafe { CreateEventW(std::ptr::null(), 1, 0, wide.as_ptr()) };
    if event.is_null() {
        return Err(format!(
            "Could not create shutdown event: {}",
            std::io::Error::last_os_error()
        ));
    }
    let control = Arc::new(Control {
        id,
        cancel: AtomicBool::new(false),
        event: Handle(event),
    });
    let job = unsafe { CreateJobObjectW(std::ptr::null(), std::ptr::null()) };
    if job.is_null() {
        return Err(std::io::Error::last_os_error().to_string());
    }
    let job = Handle(job);
    let mut limits: JOBOBJECT_EXTENDED_LIMIT_INFORMATION = unsafe { std::mem::zeroed() };
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if unsafe {
        SetInformationJobObject(
            job.0,
            JobObjectExtendedLimitInformation,
            &limits as *const _ as *const _,
            std::mem::size_of_val(&limits) as u32,
        )
    } == 0
    {
        return Err(std::io::Error::last_os_error().to_string());
    }
    let output = OpenOptions::new()
        .create(true)
        .append(true)
        .open(options.directory.join("logs/server.log"))
        .map_err(|e| e.to_string())?;
    let error = output.try_clone().map_err(|e| e.to_string())?;
    let mut command = Command::new(&options.server);
    command
        .current_dir(&options.directory)
        .env("NL_CLOUD_PATH", &options.cloud)
        .env("NL_LAUNCHER_STOP_EVENT", &event_name)
        .stdin(Stdio::null())
        .stdout(output)
        .stderr(error)
        .creation_flags(0x08000000);
    if let Some(config) = options.config_id {
        command.args(["--boot-config", &config.to_string()]);
    }
    let mut server = command
        .spawn()
        .map_err(|e| format!("Server launch failed: {e}"))?;
    if unsafe { AssignProcessToJobObject(job.0, server.as_raw_handle() as _) } == 0 {
        let error = std::io::Error::last_os_error();
        let _ = server.kill();
        let _ = server.wait();
        return Err(format!("Could not own the server process: {error}"));
    }
    log(
        &options.directory,
        &format!("server_started pid={} console=hidden", server.id()),
    );
    let start = Instant::now();
    let readiness = (|| -> Result<(), String> {
        loop {
            if let Some(code) = server.try_wait().map_err(|e| e.to_string())? {
                return Err(format!(
                    "Server exited during startup ({code}). See logs/server.log."
                ));
            }
            if options.ports.iter().all(|port| {
                TcpStream::connect_timeout(
                    &std::net::SocketAddr::from(([127, 0, 0, 1], *port)),
                    Duration::from_millis(100),
                )
                .is_ok()
            }) {
                thread::sleep(Duration::from_millis(100));
                if server.try_wait().map_err(|e| e.to_string())?.is_none() {
                    return Ok(());
                }
            }
            if start.elapsed() > options.startup_timeout {
                return Err("Server did not become ready. See logs/server.log.".into());
            }
            thread::sleep(Duration::from_millis(100));
        }
    })();
    if let Err(error) = readiness {
        shutdown(&mut server, &control, &options.directory);
        return Err(error);
    }
    let mut injector_command = Command::new(&options.injector);
    injector_command
        .current_dir(&options.directory)
        .env("INJECTOR_HEADLESS", options.injector_choice.to_string())
        .creation_flags(0x08000000);
    if let Some(ref dir) = options.game_directory {
        injector_command.env("INJECTOR_GAME_DIR", dir);
    }
    let injector = match injector_command.spawn() {
        Ok(child) => child,
        Err(error) => {
            shutdown(&mut server, &control, &options.directory);
            return Err(format!("Injector launch failed: {error}"));
        }
    };
    log(
        &options.directory,
        &format!("injector_started pid={}", injector.id()),
    );
    *guard = Some(Session {
        control: control.clone(),
        worker: None,
    });
    let worker_control = control.clone();
    let worker = thread::spawn(move || {
        let result = monitor(&options, &mut server, injector, &worker_control);
        shutdown(&mut server, &worker_control, &options.directory);
        drop(job);
        if let Ok(mut state) = active().lock() {
            if state
                .as_ref()
                .is_some_and(|s| s.control.id == worker_control.id)
            {
                *state = None;
            }
        }
        finished(result);
    });
    guard.as_mut().unwrap().worker = Some(worker);
    Ok(())
}
fn monitor(
    options: &Options,
    server: &mut Child,
    mut injector: Child,
    control: &Control,
) -> Result<(), String> {
    let mut seen = false;
    let mut absent_since = None;
    let mut injector_ended = None;
    loop {
        if control.cancel.load(Ordering::Acquire) {
            log(&options.directory, "session_cancelled");
            return Ok(());
        }
        if let Some(code) = server.try_wait().map_err(|e| e.to_string())? {
            return Err(format!(
                "Server stopped unexpectedly ({code}). See logs/server.log."
            ));
        }
        if game_running(&options.game_name)? {
            if !seen {
                log(&options.directory, "game_seen");
                seen = true;
            }
            absent_since = None;
        } else if seen {
            let since = absent_since.get_or_insert_with(Instant::now);
            if since.elapsed() > Duration::from_millis(800) {
                log(&options.directory, "game_closed");
                return Ok(());
            }
        } else if let Some(code) = injector.try_wait().map_err(|e| e.to_string())? {
            if !code.success() {
                return Err(format!("Injector exited before the game started ({code})."));
            }
            let since = injector_ended.get_or_insert_with(Instant::now);
            if since.elapsed() > Duration::from_secs(5) {
                return Err("The injector closed without a running game.".into());
            }
        }
        thread::sleep(Duration::from_millis(100));
    }
}
fn shutdown(server: &mut Child, control: &Control, directory: &std::path::Path) {
    unsafe {
        SetEvent(control.event.0);
    }
    let start = Instant::now();
    while start.elapsed() < Duration::from_secs(5) {
        match server.try_wait() {
            Ok(Some(code)) => {
                log(directory, &format!("server_stopped code={code}"));
                return;
            }
            Err(_) => break,
            _ => thread::sleep(Duration::from_millis(50)),
        }
    }
    log(directory, "server_forced_stop_after_grace_period");
    let _ = server.kill();
    let _ = server.wait();
}
fn game_running(name: &str) -> Result<bool, String> {
    let handle = unsafe { CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0) };
    if handle == INVALID_HANDLE_VALUE {
        return Err(format!("Game process lookup failed: {}", unsafe {
            GetLastError()
        }));
    }
    let handle = Handle(handle);
    let mut entry: PROCESSENTRY32W = unsafe { std::mem::zeroed() };
    entry.dwSize = std::mem::size_of_val(&entry) as u32;
    let mut ok = unsafe { Process32FirstW(handle.0, &mut entry) };
    while ok != 0 {
        let end = entry
            .szExeFile
            .iter()
            .position(|c| *c == 0)
            .unwrap_or(entry.szExeFile.len());
        if String::from_utf16_lossy(&entry.szExeFile[..end]).eq_ignore_ascii_case(name) {
            return Ok(true);
        }
        ok = unsafe { Process32NextW(handle.0, &mut entry) };
    }
    Ok(false)
}

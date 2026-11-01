//! Optional local lifecycle signal supplied only to launcher-owned server processes.

pub fn is_managed() -> bool {
    std::env::var("NL_LAUNCHER_STOP_EVENT")
        .is_ok_and(|name| !name.is_empty())
}

#[cfg(windows)]
pub async fn wait() {
    use std::ffi::c_void;
    use std::os::windows::ffi::OsStrExt;

    #[link(name = "kernel32")]
    unsafe extern "system" {
        fn OpenEventW(access: u32, inherit: i32, name: *const u16) -> *mut c_void;
        fn WaitForSingleObject(handle: *mut c_void, milliseconds: u32) -> u32;
        fn CloseHandle(handle: *mut c_void) -> i32;
    }

    struct OwnedEvent(usize);
    impl Drop for OwnedEvent {
        fn drop(&mut self) {
            unsafe { CloseHandle(self.0 as *mut c_void); }
        }
    }

    let Some(name) = std::env::var_os("NL_LAUNCHER_STOP_EVENT").filter(|s| !s.is_empty()) else {
        std::future::pending::<()>().await;
        return;
    };
    let wide: Vec<u16> = name.encode_wide().chain(Some(0)).collect();
    // Only synchronization access;the launcher retains permission to signal its event.
    let handle = unsafe { OpenEventW(0x0010_0000, 0, wide.as_ptr()) };
    if handle.is_null() {
        tracing::error!("could not open launcher shutdown event: {}", std::io::Error::last_os_error());
        return;
    }
    let event = OwnedEvent(handle as usize);
    loop {
        match unsafe { WaitForSingleObject(event.0 as *mut c_void, 0) } {
            0 => {
                tracing::info!("launcher requested shutdown");
                return;
            }
            258 => tokio::time::sleep(std::time::Duration::from_millis(100)).await,
            _ => {
                tracing::error!("launcher event wait failed: {}", std::io::Error::last_os_error());
                return;
            }
        }
    }
}

#[cfg(not(windows))]
pub async fn wait() {
    std::future::pending::<()>().await;
}

use anyhow::{Context, Result};
use base64::{engine::general_purpose::STANDARD, Engine as _};
use tokio::io::AsyncWriteExt;

use super::{util, LogEntryData, Storage};

const DEFAULT_NAME: &str = "Neverlose Pink";
const DEFAULT_STYLE: &str = include_str!("../../branding/Pink.style");

impl Storage {
    // Called after the existing content scan, so imported IDs are already reserved.
    // A saved style/settings selection always takes precedence over this default.
    pub async fn ensure_default_pink_style(&self) -> Result<Option<i32>> {
        let mut state = self.inner.write().await;
        if state.last_loaded_style_id.is_some() || state.type7_blob.is_some() {
            return Ok(None);
        }

        let mut id = state.next_entry_id.max(3);
        let path = loop {
            let path = Self::entry_path(&self.root, id, "Style", DEFAULT_NAME);
            if !path.exists() { break path; }
            id = id.checked_add(1).context("style entry IDs exhausted")?;
        };
        let next_id = id.checked_add(1).context("style entry IDs exhausted")?;
        let selection = serde_json::json!({
            (crate::config::STYLE_SELECTION_KEY_1): {
                (crate::config::STYLE_SELECTION_KEY_2): {
                    (crate::config::STYLE_SELECTION_KEY_3): id
                }
            }
        });
        let blob = STANDARD.encode(rmp_serde::to_vec_named(&selection)?);
        let mut file = tokio::fs::OpenOptions::new().write(true).create_new(true)
            .open(&path).await.context("create default pink style")?;
        if let Err(error) = file.write_all(DEFAULT_STYLE.as_bytes()).await {
            drop(file);
            let _ = tokio::fs::remove_file(&path).await;
            return Err(error).context("write default pink style");
        }
        drop(file);

        let mut next = state.clone();
        let now = util::now_iso();
        next.log.push(LogEntryData {
            entry_id: id, timestamp: util::unix_timestamp(), entry_type: "Style".to_string(),
            author: next.username.clone(), name: DEFAULT_NAME.to_string(), created_at: now.clone(),
            deleted_at: None,
        });
        next.next_entry_id = next_id;
        next.last_loaded_style_id = Some(id);
        next.type7_blob = Some(blob);
        next.type7_updated_at = Some(now);
        if let Err(error) = self.persist(&next).await {
            let _ = tokio::fs::remove_file(&path).await;
            return Err(error);
        }
        *state = next;
        Ok(Some(id))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::PathBuf;

    struct Cloud(PathBuf);
    impl Cloud {
        fn new() -> Self {
            Self(std::env::temp_dir().join(format!("neverlose-style-test-{}", uuid::Uuid::new_v4())))
        }
        async fn storage(&self) -> Storage {
            Storage::load_or_init(self.0.clone(), b"test-avatar").await.unwrap()
        }
    }
    impl Drop for Cloud {
        fn drop(&mut self) {
            assert!(self.0.starts_with(std::env::temp_dir()));
            assert!(self.0.file_name().unwrap().to_string_lossy().starts_with("neverlose-style-test-"));
            let _ = std::fs::remove_dir_all(&self.0);
        }
    }

    #[tokio::test]
    async fn branding_fresh_cloud_selects_valid_pink_style() {
        let cloud = Cloud::new();
        let storage = cloud.storage().await;
        let id = storage.ensure_default_pink_style().await.unwrap().unwrap();
        let user = storage.user_data().await;
        assert_eq!(user.last_loaded_style_id, Some(id));
        assert_eq!(storage.read_entry_content(id).await.unwrap().unwrap(), DEFAULT_STYLE);
        let bytes = STANDARD.decode(user.type7_blob.unwrap()).unwrap();
        let value: serde_json::Value = rmp_serde::from_slice(&bytes).unwrap();
        assert_eq!(value[crate::config::STYLE_SELECTION_KEY_1][crate::config::STYLE_SELECTION_KEY_2]
                         [crate::config::STYLE_SELECTION_KEY_3], id);
        let palette = STANDARD.decode(DEFAULT_STYLE.trim()).unwrap();
        let colors: Vec<serde_json::Value> = rmp_serde::from_slice(&palette).unwrap();
        assert_eq!(colors.len(), 45);
    }

    #[tokio::test]
    async fn branding_default_survives_restart_without_duplicate() {
        let cloud = Cloud::new();
        let storage = cloud.storage().await;
        let id = storage.ensure_default_pink_style().await.unwrap().unwrap();
        drop(storage);
        let reopened = cloud.storage().await;
        assert_eq!(reopened.ensure_default_pink_style().await.unwrap(), None);
        assert_eq!(reopened.log_entries().await.len(), 1);
        assert_eq!(reopened.user_data().await.last_loaded_style_id, Some(id));
    }

    #[tokio::test]
    async fn branding_explicit_builtin_choice_is_preserved() {
        let cloud = Cloud::new();
        let storage = cloud.storage().await;
        storage.set_last_loaded_style(Some(0)).await.unwrap();
        assert_eq!(storage.ensure_default_pink_style().await.unwrap(), None);
        assert_eq!(storage.user_data().await.last_loaded_style_id, Some(0));
        assert!(storage.log_entries().await.is_empty());
    }

    #[tokio::test]
    async fn branding_existing_settings_blob_is_preserved() {
        let cloud = Cloud::new();
        let storage = cloud.storage().await;
        storage.update_type7_blob(Some("existing-settings")).await.unwrap();
        let before = std::fs::read(cloud.0.join("state.json")).unwrap();
        assert_eq!(storage.ensure_default_pink_style().await.unwrap(), None);
        assert_eq!(std::fs::read(cloud.0.join("state.json")).unwrap(), before);
    }

    #[tokio::test]
    async fn branding_imported_style_file_is_not_overwritten() {
        let cloud = Cloud::new();
        let storage = cloud.storage().await;
        let existing = cloud.0.join("styles/100_Existing.style");
        tokio::fs::write(&existing, DEFAULT_STYLE).await.unwrap();
        storage.scan_new_content().await.unwrap();
        let id = storage.ensure_default_pink_style().await.unwrap().unwrap();
        assert!(id > 100);
        assert_eq!(tokio::fs::read_to_string(existing).await.unwrap(), DEFAULT_STYLE);
    }
}

use std::path::{Path, PathBuf};

use crate::config::{Resolution, ScalingQuality, VanillaVersion};
use crate::fs::resolve_existing_components;
use crate::get_assets_dir;

use super::{Cli, CliError, Ja2Json, Ja2JsonError};

pub const SAVED_GAME_DIR: &str = "SavedGames";

/// File in the stracciatella home that caches the guessed resource version (iOS only)
#[cfg(target_os = "ios")]
const GUESSED_RESOURCE_VERSION_FILE_NAME: &str = "guessed_resversion.txt";

/// Names and sizes of the files in the data dir, used to detect changed game data
#[cfg(target_os = "ios")]
fn data_dir_fingerprint(data_dir: &Path) -> String {
    let mut entries: Vec<String> = std::fs::read_dir(data_dir)
        .map(|dir| {
            dir.filter_map(Result::ok)
                .filter_map(|entry| {
                    let metadata = entry.metadata().ok()?;
                    metadata.is_file().then(|| {
                        format!(
                            "{} {}",
                            entry.file_name().to_string_lossy().to_lowercase(),
                            metadata.len()
                        )
                    })
                })
                .collect()
        })
        .unwrap_or_default();
    entries.sort();
    entries.join("\n")
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum EngineOptionsError {
    Cli(CliError),
    Ja2Json(Ja2JsonError),
    MissingGameDir,
    /// The game dir does not contain a `Data` folder (used on iOS, where there is no launcher)
    MissingGameData(PathBuf),
    CreatingDefaultSaveGameDirFailed(PathBuf, String),
}

impl std::fmt::Display for EngineOptionsError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            EngineOptionsError::Cli(e) => write!(f, "Error evaluating CLI arguments: {}", e),
            EngineOptionsError::Ja2Json(e) => write!(f, "Error loading JSON configuration: {}", e),
            EngineOptionsError::MissingGameDir => write!(
                f,
                "Vanilla game directory has to be set either in config file or per command line switch"
            ),
            EngineOptionsError::MissingGameData(path) => write!(
                f,
                "No game data found. Copy the folder `Data` of your original Jagged Alliance 2 installation into `{}` (Files app: On My iPad > JA2 Stracciatella).\n\nKeine Spieldaten gefunden. Kopiere den Ordner `Data` deiner Original-Installation nach `{}` (Dateien-App: Auf meinem iPad > JA2 Stracciatella).",
                path.display(),
                path.display()
            ),
            EngineOptionsError::CreatingDefaultSaveGameDirFailed(path, e) => write!(
                f,
                "Error creating default save game dir `{:?}`: {}",
                path, e
            ),
        }
    }
}

impl std::error::Error for EngineOptionsError {}

impl From<CliError> for EngineOptionsError {
    fn from(c: CliError) -> Self {
        EngineOptionsError::Cli(c)
    }
}

impl From<Ja2JsonError> for EngineOptionsError {
    fn from(c: Ja2JsonError) -> Self {
        EngineOptionsError::Ja2Json(c)
    }
}

/// Default Unfinished Business data directory inside the vanilla game dir
const UNFINISHED_BUSINESS_DEFAULT_DIR: &str = "Data-UB";

/// Struct that is used to store the engines configuration parameters
#[derive(Debug, PartialEq)]
pub struct EngineOptions {
    /// Path to configuration directory in the user's home directory
    pub stracciatella_home: PathBuf,
    /// Path to the vanilla game directory
    pub vanilla_game_dir: PathBuf,
    /// Path to the assets directory included with Stracciatella
    pub assets_dir: PathBuf,
    /// Path to the save game directory (usually within stracciatella_home)
    pub save_game_dir: PathBuf,
    /// Path to the Unfinished Business data directory (empty means `Data-UB` in the vanilla game dir)
    pub unfinished_business_dir: PathBuf,
    /// List of enabled mods
    pub mods: Vec<String>,
    /// Resolution the game will start in
    pub resolution: Resolution,
    /// Gamma correction parameter
    pub brightness: f32,
    /// Vanilla game version that the user is in posession of
    pub resource_version: VanillaVersion,
    /// Whether to show help on startup and exit
    pub show_help: bool,
    /// Whether to run unittests on startup and exit
    pub run_unittests: bool,
    /// Wether to run the editor instead of the game itself
    pub run_editor: bool,
    /// Whether to start the game in fullscreen
    pub start_in_fullscreen: bool,
    /// Whether to start the game in windowed mode
    pub start_in_window: bool,
    /// Scaling quality that is used when scaling up game resources
    pub scaling_quality: ScalingQuality,
    /// Whether to start in debug mode
    pub start_in_debug_mode: bool,
    /// Whether to enable sound
    pub start_without_sound: bool,
    /// Whether to enum-gen for Lua
    pub run_enum_gen: bool,
}

impl Default for EngineOptions {
    fn default() -> EngineOptions {
        EngineOptions {
            stracciatella_home: PathBuf::from(""),
            vanilla_game_dir: PathBuf::from(""),
            assets_dir: PathBuf::from(""),
            save_game_dir: PathBuf::from(""),
            unfinished_business_dir: PathBuf::from(""),
            mods: vec![],
            resolution: Resolution::default(),
            brightness: -1.0,
            resource_version: VanillaVersion::ENGLISH,
            show_help: false,
            run_unittests: false,
            run_editor: false,
            start_in_fullscreen: false,
            start_in_window: true,
            scaling_quality: ScalingQuality::default(),
            start_in_debug_mode: false,
            start_without_sound: false,
            run_enum_gen: false,
        }
    }
}

impl EngineOptions {
    /// Construct an EngineOptions instance from home directory and Cli arguments
    ///
    /// Takes Cli arguments and JSON configuration file into account. It will also
    /// create a default JSON configuration file if it does not exist yet.
    pub fn from_home_and_args(
        stracciatella_home: &Path,
        args: &[String],
    ) -> Result<EngineOptions, EngineOptionsError> {
        let mut engine_options = EngineOptions::default();
        let cli = Cli::from_args(args);
        let ja2_json = Ja2Json::from_stracciatella_home(stracciatella_home);

        ja2_json.ensure_existence()?;
        ja2_json.apply_to_engine_options(&mut engine_options)?;
        cli.apply_to_engine_options(&mut engine_options)?;

        #[cfg(target_os = "ios")]
        let guess_resource_version =
            Self::apply_ios_defaults(stracciatella_home, &ja2_json, &mut engine_options)?;

        if engine_options.vanilla_game_dir == PathBuf::from("") {
            return Err(EngineOptionsError::MissingGameDir);
        }

        engine_options.stracciatella_home =
            resolve_existing_components(stracciatella_home, None, true);
        engine_options.assets_dir = resolve_existing_components(&get_assets_dir(), None, true);
        engine_options.vanilla_game_dir =
            resolve_existing_components(&engine_options.vanilla_game_dir, None, true);

        engine_options.ensure_save_game_directory()?;

        #[cfg(target_os = "ios")]
        if guess_resource_version {
            Self::guess_resource_version_cached(&mut engine_options);
        }

        Ok(engine_options)
    }

    /// iOS has no launcher, so the game dir defaults to the app's Documents folder
    /// (the parent of the stracciatella home). Returns whether the resource version
    /// still needs to be guessed because ja2.json does not specify one.
    #[cfg(target_os = "ios")]
    fn apply_ios_defaults(
        stracciatella_home: &Path,
        ja2_json: &Ja2Json,
        engine_options: &mut EngineOptions,
    ) -> Result<bool, EngineOptionsError> {
        if engine_options.vanilla_game_dir.as_os_str().is_empty() {
            engine_options.vanilla_game_dir = stracciatella_home
                .parent()
                .map(Path::to_path_buf)
                .unwrap_or_default();
        }
        let game_dir = resolve_existing_components(&engine_options.vanilla_game_dir, None, true);
        let data_dir = resolve_existing_components(Path::new("Data"), Some(&game_dir), true);
        if !data_dir.is_dir() {
            return Err(EngineOptionsError::MissingGameData(game_dir));
        }
        Ok(!ja2_json.has_resource_version())
    }

    /// Guess the version of the game data (e.g. German or English).
    ///
    /// Guessing hashes the whole game data, so the result is cached together with a
    /// fingerprint of the `Data` folder. The guess is only repeated when the data
    /// changes, e.g. after copying the data of another game version. The result is
    /// deliberately not written to ja2.json: a value there would stick even after
    /// the data was replaced.
    #[cfg(target_os = "ios")]
    fn guess_resource_version_cached(engine_options: &mut EngineOptions) {
        let cache_path = engine_options
            .stracciatella_home
            .join(GUESSED_RESOURCE_VERSION_FILE_NAME);
        let data_dir = resolve_existing_components(
            Path::new("Data"),
            Some(&engine_options.vanilla_game_dir),
            true,
        );
        let fingerprint = data_dir_fingerprint(&data_dir);

        let cached = std::fs::read_to_string(&cache_path)
            .ok()
            .and_then(|content| {
                let (version, cached_fingerprint) = content.split_once('\n')?;
                (cached_fingerprint == fingerprint)
                    .then(|| version.parse::<VanillaVersion>().ok())?
            });
        if let Some(version) = cached {
            log::info!("Using cached guessed resource version: {:?}", version);
            engine_options.resource_version = version;
            return;
        }

        let game_dir = engine_options
            .vanilla_game_dir
            .to_string_lossy()
            .to_string();
        match crate::guess::guess_vanilla_version(&game_dir).vanilla_version {
            Some(version) => {
                log::info!("Guessed resource version: {:?}", version);
                engine_options.resource_version = version;
                let content = format!("{:?}\n{}", version, fingerprint);
                if let Err(e) = std::fs::write(&cache_path, content) {
                    log::warn!("Could not cache guessed resource version: {}", e);
                }
            }
            None => log::warn!("Could not guess resource version, using default"),
        }
    }

    /// Sets the save game folder to default if it is not set and ensures it exists
    fn ensure_save_game_directory(&mut self) -> Result<(), EngineOptionsError> {
        let default_save_game_dir = resolve_existing_components(
            Path::new(SAVED_GAME_DIR),
            Some(&self.stracciatella_home),
            true,
        );

        if self.save_game_dir == Path::new("") && self.stracciatella_home != Path::new("") {
            self.save_game_dir = default_save_game_dir.clone()
        }

        if self.save_game_dir == default_save_game_dir {
            if !self.save_game_dir.exists() {
                std::fs::create_dir(&self.save_game_dir).map_err(|e| {
                    EngineOptionsError::CreatingDefaultSaveGameDirFailed(
                        self.save_game_dir.clone(),
                        e.to_string(),
                    )
                })?;
            }
        } else {
            self.save_game_dir = resolve_existing_components(&self.save_game_dir, None, true);
        }

        Ok(())
    }

    /// Checks whether a specific mod is enabled
    pub fn is_mod_enabled(&self, name: &str) -> bool {
        self.mods.contains(&name.to_lowercase())
    }

    /// Path of the Unfinished Business data directory: `unfinished_business_dir`
    /// if set, otherwise `Data-UB` in the vanilla game dir (case-insensitive).
    /// The directory might not exist.
    pub fn unfinished_business_data_dir(&self) -> PathBuf {
        if self.unfinished_business_dir != Path::new("") {
            resolve_existing_components(&self.unfinished_business_dir, None, true)
        } else {
            resolve_existing_components(
                Path::new(UNFINISHED_BUSINESS_DEFAULT_DIR),
                Some(&self.vanilla_game_dir),
                true,
            )
        }
    }
}

#[cfg(test)]
mod tests {
    use std::io::prelude::*;

    use tempfile::TempDir;

    use super::*;
    use crate::fs;
    use crate::fs::File;

    pub fn write_temp_folder_with_ja2_json(contents: &[u8]) -> TempDir {
        let dir = TempDir::new().unwrap();
        let ja2_home_dir = dir.path().join(".ja2");
        let file_path = ja2_home_dir.join("ja2.json");

        fs::create_dir(ja2_home_dir).unwrap();
        let mut f = File::create(file_path).unwrap();
        f.write_all(contents).unwrap();
        f.sync_all().unwrap();

        dir
    }

    #[test]
    fn build_engine_options_from_home_and_args_should_overwrite_json_with_command_line_args() {
        let temp_dir = write_temp_folder_with_ja2_json(b"{ \"game_dir\": \"/some/place/where/the/data/is\", \"res\": \"1024x768\", \"fullscreen\": true }");
        let args = vec![
            String::from("ja2"),
            String::from("--res"),
            String::from("1100x480"),
        ];
        let home = temp_dir.path().join(".ja2");

        let engine_options = EngineOptions::from_home_and_args(&home, &args).unwrap();

        assert_eq!(engine_options.resolution.0, 1100);
        assert_eq!(engine_options.resolution.1, 480);
        assert!(engine_options.start_in_fullscreen);
    }

    #[test]
    fn build_engine_options_from_home_and_args_should_return_an_error_if_datadir_is_not_set() {
        let temp_dir =
            write_temp_folder_with_ja2_json(b"{ \"res\": \"1024x768\", \"fullscreen\": true }");
        let args = vec![
            String::from("ja2"),
            String::from("--res"),
            String::from("1100x480"),
        ];
        let home = temp_dir.path().join(".ja2");
        let engine_options_res = EngineOptions::from_home_and_args(&home, &args);

        assert_eq!(engine_options_res, Err(EngineOptionsError::MissingGameDir));
    }

    #[test]
    fn build_engine_options_from_home_and_args_should_ensure_default_save_game_dir() {
        let temp_dir =
            write_temp_folder_with_ja2_json(b"{ \"game_dir\": \"/some/place/where/the/data/is\", \"res\": \"1024x768\", \"fullscreen\": true }");
        let args = vec![String::from("ja2")];
        let home = temp_dir.path().join(".ja2");

        let engine_options = EngineOptions::from_home_and_args(&home, &args).unwrap();
        let expected_save_game_dir = temp_dir.path().join(".ja2/SavedGames");

        assert!(expected_save_game_dir.is_dir());
        assert_eq!(engine_options.save_game_dir, expected_save_game_dir);
    }

    #[test]
    fn build_engine_options_from_home_and_args_should_use_custom_save_game_dir() {
        let save_temp_dir = TempDir::new().unwrap();
        let ja2_json = format!(
            "{{ \"save_game_dir\": {}, \"game_dir\": \"/some/place/where/the/data/is\", \"res\": \"1024x768\", \"fullscreen\": true }}",
            serde_json::to_string(&save_temp_dir.path().join("saves").to_string_lossy()).unwrap()
        );
        let temp_dir = write_temp_folder_with_ja2_json(ja2_json.as_bytes());
        let args = vec![String::from("ja2")];
        let home = temp_dir.path().join(".ja2");
        let save_dir = save_temp_dir.path().join("Saves");

        std::fs::create_dir(&save_dir).unwrap();
        std::fs::write(save_dir.join("testfile"), "").unwrap();

        let engine_options = EngineOptions::from_home_and_args(&home, &args).unwrap();

        assert!(engine_options.save_game_dir.is_dir());
        assert!(engine_options.save_game_dir.join("testfile").exists())
    }

    #[test]
    fn ub_data_dir_defaults_to_data_ub_in_game_dir() {
        let temp_dir = TempDir::new().unwrap();
        std::fs::create_dir(temp_dir.path().join("Data-UB")).unwrap();
        let engine_options = EngineOptions {
            vanilla_game_dir: temp_dir.path().to_path_buf(),
            ..EngineOptions::default()
        };

        let ub_dir = engine_options.unfinished_business_data_dir();

        assert!(ub_dir.ends_with("Data-UB"), "{}", ub_dir.display());
        assert!(ub_dir.is_dir());
    }

    #[test]
    fn ub_data_dir_ignores_case() {
        let temp_dir = TempDir::new().unwrap();
        std::fs::create_dir(temp_dir.path().join("data-ub")).unwrap();
        let engine_options = EngineOptions {
            vanilla_game_dir: temp_dir.path().to_path_buf(),
            ..EngineOptions::default()
        };

        let ub_dir = engine_options.unfinished_business_data_dir();

        // NTFS ignores case: there the path keeps the spelling "Data-UB"
        #[cfg(not(windows))]
        assert_eq!(ub_dir, temp_dir.path().join("data-ub"));
        #[cfg(windows)]
        assert_eq!(
            ub_dir.to_string_lossy().to_lowercase(),
            temp_dir
                .path()
                .join("data-ub")
                .to_string_lossy()
                .to_lowercase()
        );
        assert!(ub_dir.is_dir());
    }

    #[test]
    fn ub_data_dir_option_wins() {
        let temp_dir = TempDir::new().unwrap();
        std::fs::create_dir(temp_dir.path().join("Data-UB")).unwrap();
        let option_dir = temp_dir.path().join("somewhere/ub-data");
        std::fs::create_dir_all(&option_dir).unwrap();
        let engine_options = EngineOptions {
            vanilla_game_dir: temp_dir.path().to_path_buf(),
            unfinished_business_dir: option_dir.clone(),
            ..EngineOptions::default()
        };

        assert_eq!(engine_options.unfinished_business_data_dir(), option_dir);
    }

    #[test]
    fn ub_data_dir_missing() {
        let temp_dir = TempDir::new().unwrap();
        let engine_options = EngineOptions {
            vanilla_game_dir: temp_dir.path().to_path_buf(),
            ..EngineOptions::default()
        };

        assert!(!engine_options.unfinished_business_data_dir().is_dir());
    }

    #[cfg(windows)]
    #[test]
    fn unfinished_business_dir_windows_path_is_found() {
        let data_temp_dir = TempDir::new().unwrap();
        let game_dir = format!("{}\\JA2", data_temp_dir.path().display());
        let ub_dir = format!(
            "{}\\Unfinished Business\\Data",
            data_temp_dir.path().display()
        );
        assert!(!ub_dir.contains('/'), "{}", ub_dir);
        std::fs::create_dir_all(&game_dir).unwrap();
        std::fs::create_dir_all(&ub_dir).unwrap();
        std::fs::create_dir(Path::new(&game_dir).join("dAtA-uB")).unwrap();
        let args = vec![String::from("ja2")];

        // unfinished_business_dir as a backslash path with spaces
        let ja2_json = format!(
            "{{ \"game_dir\": {}, \"unfinished_business_dir\": {} }}",
            serde_json::to_string(&game_dir).unwrap(),
            serde_json::to_string(&ub_dir).unwrap()
        );
        let temp_dir = write_temp_folder_with_ja2_json(ja2_json.as_bytes());
        let home = temp_dir.path().join(".ja2");
        let engine_options = EngineOptions::from_home_and_args(&home, &args).unwrap();

        assert_eq!(
            engine_options.unfinished_business_dir,
            PathBuf::from(&ub_dir)
        );
        assert!(engine_options.unfinished_business_data_dir().is_dir());

        // without it, Data-UB in any case next to the game data
        let ja2_json = format!(
            "{{ \"game_dir\": {} }}",
            serde_json::to_string(&game_dir).unwrap()
        );
        let temp_dir = write_temp_folder_with_ja2_json(ja2_json.as_bytes());
        let home = temp_dir.path().join(".ja2");
        let engine_options = EngineOptions::from_home_and_args(&home, &args).unwrap();
        let found = engine_options.unfinished_business_data_dir();

        assert!(found.is_dir(), "{}", found.display());
        // NTFS ignores case: the path keeps the spelling "Data-UB"
        assert_eq!(
            found.to_string_lossy().to_lowercase(),
            Path::new(&game_dir)
                .join("data-ub")
                .to_string_lossy()
                .to_lowercase()
        );
    }
}

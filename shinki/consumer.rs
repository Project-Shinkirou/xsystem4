//! Local consumer check. Compile as a binary in a private export of Manager 0.7.0 core-distribution.
use shinki_emu_core_distribution::core_package::*;
use shinki_emu_core_host::LoadedFamilyPlugin;
use std::path::PathBuf;
fn main() -> Result<(), String> {
    let zip = PathBuf::from(std::env::args_os().nth(1).expect("ZIP path"))
        .canonicalize()
        .unwrap();
    let temp = tempfile::tempdir().unwrap();
    let cores = temp.path().join("cores");
    let pkg = stage_package_v2(
        &zip,
        &cores,
        InstallSource::Local,
        InstallIntent::Install,
        None,
    )?;
    assert_eq!(pkg.manifest.plugin_id, "xsystem4");
    let errors = apply_pending_v2(&cores);
    assert!(errors.is_empty(), "{errors:?}");
    let dir = cores.join("shinki_emu_xsystem4");
    let installed = read_package_v2(&dir)?;
    verify_package_v2(&dir, &installed)?;
    println!("Manager 0.7.0 install, apply, read and verify passed");
    let lib =
        LoadedFamilyPlugin::load_for_plugin(dir.join(&installed.manifest.library), "xsystem4")
            .map_err(|e| e.to_string())?;
    let d = lib.manager_descriptor();
    assert_eq!(d.plugin_id, "xsystem4");
    assert_eq!(d.family_id, "system4");
    println!(
        "LoadedFamilyPlugin verified {} / {}",
        d.family_id, d.plugin_id
    );
    Ok(())
}

use std::{env, fs, path::PathBuf, process::Command};

fn run(cmd: &mut Command) {
    let status = cmd.status().expect("start native build tool");
    assert!(status.success(), "{cmd:?} returned {status}");
}

fn main() {
    let target = env::var("TARGET").unwrap();
    assert_eq!(
        env::var("HOST").unwrap(),
        target,
        "native checks run on the target host"
    );
    let root = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap());
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    let build = out.join("build");
    println!("cargo:rerun-if-env-changed=SHINKI_COREKIT_ROOT");
    let include = env::var_os("SHINKI_COREKIT_ROOT")
        .map(PathBuf::from)
        .unwrap_or_else(|| root.parent().unwrap().join("corekit"))
        .join("Source/FamilyApi/shinki-emu-abi/include");
    for path in [
        ".shinki",
        "shinki",
        "subprojects/libsys4/COPYING",
        "COPYING",
    ] {
        println!("cargo:rerun-if-changed={path}");
    }
    println!("cargo:rerun-if-changed={}", include.display());
    run(Command::new("cmake")
        .args(["-S", ".shinki", "-B"])
        .arg(&build)
        .args(["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"])
        .arg(format!("-DCOREKIT_INCLUDE={}", include.display())));
    run(Command::new("cmake").arg("--build").arg(&build));
    run(Command::new("ctest")
        .arg("--test-dir")
        .arg(&build)
        .arg("--output-on-failure"));
    let library = build.join("bin").join(format!(
        "{}shinki_emu_xsystem4{}",
        env::consts::DLL_PREFIX,
        env::consts::DLL_SUFFIX
    ));
    assert!(library.is_file());
    println!("cargo:rerun-if-env-changed=SHINKI_XSYSTEM4_WORKER");
    println!("cargo:rerun-if-env-changed=CORE_ATTRIBUTION");
    let mut resources = Vec::new();
    if let Some(worker) = env::var_os("SHINKI_XSYSTEM4_WORKER") {
        let worker = PathBuf::from(worker)
            .canonicalize()
            .expect("worker staging directory");
        for item in ["xsystem4.exe", "fonts", "shaders", "debugger.scm"] {
            assert!(worker.join(item).exists(), "missing worker asset {item}");
        }
        println!("cargo:rerun-if-changed={}", worker.display());
        resources.push(serde_json::json!({"source":worker,"dest":"Resources/xsystem4"}));
    }
    assert!(
        env::var("CORE_ATTRIBUTION").unwrap_or_default().is_empty() || !resources.is_empty(),
        "standalone releases require the complete worker"
    );
    let report = serde_json::json!({
        "plugin_id": "xsystem4",
        "target": target,
        "artifact_kind": "native-shared",
        "native_library": library,
        "resources": resources,
        "licenses": [
            {"source":root.join("COPYING"),"dest":"licenses/xsystem4-COPYING"},
            {"source":root.join("subprojects/libsys4/COPYING"),"dest":"licenses/libsys4-COPYING"}
        ]
    });
    fs::write(out.join("core-build.json"), report.to_string()).unwrap();
}

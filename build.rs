fn main() {
    println!("cargo::rerun-if-changed=src/rccwbgt.c");
    println!("cargo::rerun-if-changed=src/model.h");
    println!("cargo::rerun-if-changed=include/rccwbgt.h");

    cc::Build::new()
        .std("c11")
        .include("include")
        .file("src/rccwbgt.c")
        .compile("rccwbgt");

    if std::env::var("CARGO_CFG_TARGET_ENV").unwrap() != "msvc" {
        println!("cargo::rustc-link-lib=m");
    }
}

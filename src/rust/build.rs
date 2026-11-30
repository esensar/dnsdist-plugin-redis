fn main() {
    cxx_build::bridge("src/lib.rs")
        .std("c++17")
        .compile("cuckoo_clock_rust");

    println!("cargo:rerun-if-changed=src/lib.rs");
}

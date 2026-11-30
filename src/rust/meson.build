# Mostly taken from dnsdist rust library build code
# https://github.com/PowerDNS/pdns/blob/53fa351f3cd6bcbeb14579d7974d82207c40b7d6/pdns/dnsdistdist/dnsdist-rust-lib/rust/meson.build
#
cargo = find_program('cargo')
build = find_program('build_lib')
infile = 'Cargo.toml'
outfile = 'libcuckoo_clock_rust.a'

env = environment()
env.set('_defaultCARGO', cargo.full_path())
env.set('SYSCONFDIR', conf.get('SYSCONFDIR'))
env.set('builddir', '.')
env.set('generatedheadersdir', meson.current_build_dir() + '/..')
env.set('srcdir', meson.current_source_dir())
# The two calls below set the env var to an empty string if it does not exist already and leave it alone otherwise
env.append('RUST_TARGET', '', separator: '')
env.append('RUSTC_TARGET_ARCH', '', separator: '')


lib_cuckoo_clock_rust = custom_target(outfile,
  output: [outfile, 'cxx.h'],
  input: infile,
  command: [build],
  depend_files: [
    'Cargo.toml',
    'Cargo.lock',
    'src/lib.rs',
  ],
  env: env,
  console: true,
)

dep_cuckoo_clock_rust_lib = declare_dependency(
  link_with: lib_cuckoo_clock_rust[0],
  sources: lib_cuckoo_clock_rust[1],
  include_directories: [include_directories('.')],
)


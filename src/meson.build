dep_redis = dependency('hiredis', required: true)

if not dep_redis.found()
  if cxx.has_header('hiredis/hiredis.h', required: false)
    if cxx.has_function('redisConnect', args: ['-lhiredis'])
      dep_redis = declare_dependency(link_args: ['-lhiredis'])
    endif
  endif
endif

summary('Redis', dep_redis.found(), bool_yn: true, section: 'Key-Value')
if dep_redis.found()
  summary('Redis version', dep_redis.version(), bool_yn: true, section: 'Key-Value')
endif

subdir('rust')

plugin_sources = files(
  'redis.cc',
  'redis-kvs.cc',
  'redis-plugin.cc',
  'dnsdist-lua-bindings-cache.cc',
  'dnsdist-lua-bindings-redis.cc',
)

plugin_extras = files(
)

plugin_deps = [dep_pdns, dep_probds, dep_lua, dep_redis, dep_yahttp, dep_protozero, dep_cuckoo_clock_rust_lib]

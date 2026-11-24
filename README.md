# dnsdist redis plugin

This [dnsdist](https://www.dnsdist.org) plugin provides Redis access in dnsdist, either directly through client or as a [KeyValueStore](https://www.dnsdist.org/reference/kvs.html?h=keyvaluestore#lua-KeyValueStore). Check out [docs](./docs) for more information.

This plugin additionally provides generic cache, useful in combination with Redis, as well as bloom and cuckoo filters.

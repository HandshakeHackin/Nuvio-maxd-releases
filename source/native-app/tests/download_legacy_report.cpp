// Bridge for proving the old capacity bug with the unchanged old implementation.
#include "download_storage.hpp"
namespace sx::downloads {
StorageInfo storage_info(const std::string& p) {
 const auto available=storage_free_bytes(p);Diagnostic d;
 d.method=CapacityMethod::host_stat;d.available_known=bool(available);
 d.available=available.value_or(0);if(!available)d.step=Step::storage_query;
 return {available,d};
}
}

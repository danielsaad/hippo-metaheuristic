#ifndef CEC_DATA_LOADER_HPP
#define CEC_DATA_LOADER_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cec {

enum class CecSuite : uint8_t {
    Cec2017 = 0,
    Cec2022 = 1,
};

struct CecTransformData {
    uint32_t dimension = 0;
    uint32_t component_count = 1;
    std::vector<double> shift;
    std::vector<double> rotation;
    std::vector<int> shuffle;
};

std::string resolve_cec_data_dir(CecSuite suite, std::string_view override_dir = {});

std::shared_ptr<const CecTransformData> load_cec_transform_data(CecSuite suite, int function_id,
                                                                uint32_t dimension,
                                                                std::string_view override_dir = {});

} // namespace cec

#endif // CEC_DATA_LOADER_HPP

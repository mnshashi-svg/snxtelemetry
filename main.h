#ifndef _SNX_MAIN_TEL_H
#define _SNX_MAIN_TEL_H
static std::shared_ptr<SnxMeter> ReadMeterConfig(const nlohmann::json &meter_json, std::shared_ptr<metrics_sdk::MeterProvider> provider);
static std::shared_ptr<SnxMeterGroup> ReadMeterGroupConfig(const std::string &file_path, std::shared_ptr<metrics_sdk::MeterProvider> provider);
static void PrintMeterGroup(std::shared_ptr<SnxMeterGroup>  group);
static void ChangeMeterGroup(std::shared_ptr<SnxMeterGroup>  group);

#endif

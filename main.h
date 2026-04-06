#ifndef _SNX_MAIN_TEL_H
#define _SNX_MAIN_TEL_H
class SentriMetricProvider {

private: 
	std::string tenant_name;
	std::string tenant_pfx_cur_ver;
	otlp::OtlpGrpcMetricExporterOptions exporter_options;
 	metrics_sdk::PeriodicExportingMetricReaderOptions reader_options;
	std::shared_ptr<metrics_sdk::MeterProvider> _shared_sdk_provider;
	
public:

	SentriMetricProvider(char *tid, char *pkey, char *ep, int readinterval) {
		tenant_name.assign(tid);
		tenant_pfx_cur_ver.assign(pkey);
    exporter_options.endpoint = ep;

		auto res = resource::Resource::Create({
        {"service.name", "mstest"},
        {"tenant_id", tenant_name.c_str()},
        {"tenant_pkey", tenant_pfx_cur_ver.c_str()}
    });
		exporter_options.aggregation_temporality = otlp::PreferredAggregationTemporality::kDelta;
  	auto exporter = otlp::OtlpGrpcMetricExporterFactory::Create(exporter_options);

  	reader_options.export_interval_millis = std::chrono::milliseconds(readinterval);
  	reader_options.export_timeout_millis  = std::chrono::milliseconds(1000);

  	auto reader = metrics_sdk::PeriodicExportingMetricReaderFactory::Create(std::move(exporter), reader_options);
		auto temp_views = metrics_sdk::ViewRegistryFactory::Create();
  	auto context = metrics_sdk::MeterContextFactory::Create(std::move(temp_views), res);
  	context->AddMetricReader(std::move(reader));
  	auto sdk_provider = metrics_sdk::MeterProviderFactory::Create(std::move(context));
		
  	_shared_sdk_provider = std::move(sdk_provider);
/* these 2 can be removed later 
  	api_provider.assign(_shared_sdk_provider);
  	metrics_api::Provider::SetMeterProvider(api_provider);
*/
	}

	std::shared_ptr<metrics_sdk::MeterProvider> getProvider() {
		return _shared_sdk_provider;
	}
	
};
class SentriLogProvider {
private:
	std::shared_ptr<opentelemetry::sdk::logs::LoggerProvider> logger_provider;
	otlp::OtlpGrpcLogRecordExporterOptions log_opts;
public: 
	SentriLogProvider(char *tid, char *pkey, char *ep,int interval) {
		auto res = resource::Resource::Create({
			{"service.name", "mnshashi_test"},
			{"tenant_id", tid},
			{"tenant_pkey", pkey}
		});
		log_opts.endpoint = ep;
		std::shared_ptr<otlp::OtlpGrpcClient> shared_client = otlp::OtlpGrpcClientFactory::Create(log_opts);
		logs_sdk::BatchLogRecordProcessorOptions options;
		options.max_queue_size = 2048;
		options.max_export_batch_size = 512;
		options.schedule_delay_millis = std::chrono::milliseconds(interval);
		options.export_timeout_millis = std::chrono::milliseconds(30000);

		// Create OTLP exporter instance
		auto exporter   = otlp::OtlpGrpcLogRecordExporterFactory::Create(log_opts, shared_client);
		//auto processor  = logs_sdk::SimpleLogRecordProcessorFactory::Create(std::move(exporter));
		auto processor = std::make_unique<logs_sdk::BatchLogRecordProcessor>(
										std::move(exporter), options);
		logger_provider = logs_sdk::LoggerProviderFactory::Create(std::move(processor), res);

		/* Set the global logger provider
			 std::shared_ptr<opentelemetry::logs::LoggerProvider> api_provider = logger_provider;
			 logs_sdk::Provider::SetLoggerProvider(api_provider);
		 */
	}
	~SentriLogProvider() {
  // We call ForceFlush to prevent to cancel running exportings, It's optional.
  	if (logger_provider) {
			logger_provider->ForceFlush();
		}
		logger_provider.reset();
	}

	opentelemetry::nostd::shared_ptr<logs::Logger> getLogger(const char *name, const char * version) {
  	return logger_provider->GetLogger(name, version);
	}
};
static std::shared_ptr<SnxMeter> ReadMeterConfig(const nlohmann::json &meter_json, std::shared_ptr<metrics_sdk::MeterProvider> provider);
static std::shared_ptr<SnxMeterGroup> ReadMeterGroupConfig(const std::string &file_path, std::shared_ptr<metrics_sdk::MeterProvider> provider);
static void PrintMeterGroup(std::shared_ptr<SnxMeterGroup>  group);
static void ChangeMeterGroup(std::shared_ptr<SnxMeterGroup>  group);

#endif

#ifndef _SNX_TELMETRY_H
#define _SNX_TELMETRY_H
#include <map>
#include <stdexcept>
#include "json.hpp"
#include "snx_telemetry_internal.h"

enum InstrumentKind
{
  INSTRUMENT_KIND_UNKNOWN = 0,
  INSTRUMENT_KIND_U64_COUNTER,
  INSTRUMENT_KIND_I64_UPDOWN_COUNTER,
  INSTRUMENT_KIND_DOUBLE_HISTOGRAM,
  INSTRUMENT_KIND_OBSERVABLE_GAUGE,
  INSTRUMENT_KIND_OBSERVABLE_UPDOWN_COUNTER,
  INSTRUMENT_KIND_OBSERVABLE_COUNTER
};

class InstrumentConfig
{
private:
  std::string name;
  std::string description;
  std::string type;
  std::string unit;
  std::string callback;
	InstrumentKind kind;
	int id_;
public: 
	InstrumentConfig(std::string name_, std::string description_, std::string type_,
		std::string unit_, std::string callback_) {
			name = name_; description = description_ ; type = type_; unit = unit_; callback = callback_;
	}
	void setKind(InstrumentKind ki) {
		kind = ki;
	}
	InstrumentKind getKind() {
		return kind;
	}
	std::string getCallback() {
		return callback;
	}
	std::string getUnit() {
		return unit;
	}
	std::string getType() {
		return type;
	}
	std::string getDescription() {
		return description;
	}
	std::string getName() {
		return name;
	}
	void setId(int id) {
		id_ = id;
	}
		
	int getId() {
		return id_;
	}

	
};

/* provider should be stored in the Meter */
class SnxMeter
{
public:
  SnxMeter()
  {
  }

  SnxMeter(const std::string &name, const std::string &version, const std::string &schema_url,
      std::shared_ptr<metrics_sdk::MeterProvider> provider)
  {
		name_ = name;
		version_ = version; schema_url_ = schema_url;
		provider_ = provider;
		meter_ = provider->GetMeter(name_, version_,schema_url_ );

  }

  void AddInstrument(std::shared_ptr<InstrumentConfig> config)
  {
    if (config->getName().empty())
    {
      throw std::runtime_error("Instrument name cannot be empty");
    }

    if (instruments_.count(config->getName()) != 0)
    {
      throw std::runtime_error("Duplicate instrument name in meter '" + name_ + "': " + config->getName());
    }

    instruments_[config->getName()] = config;
		switch(config->getKind()) {
		case INSTRUMENT_KIND_U64_COUNTER: {
			auto ins_=
    	u64_counters[config->getName()] =
        meter_->CreateUInt64Counter(config->getName(), config->getDescription(), config->getUnit());
				cntrsvec_.push_back(ins_);
				config->setId(cntrsvec_.size() -1);
			}
			break;
		case INSTRUMENT_KIND_I64_UPDOWN_COUNTER: {
			auto ins_=
    	i64_updown_counters[config->getName()] =
        meter_->CreateInt64UpDownCounter(config->getName(), config->getDescription(), config->getUnit());
				upcntrsvec_.push_back(ins_);
				config->setId(upcntrsvec_.size() -1);
			}
			break;
		case INSTRUMENT_KIND_DOUBLE_HISTOGRAM: {
			auto ins_ =
    	double_histograms[config->getName()] =
        meter_->CreateDoubleHistogram(config->getName(), config->getDescription(), config->getUnit());
				histvec_.push_back(ins_);
				config->setId(histvec_.size() -1);
			}	
			break;
		case INSTRUMENT_KIND_OBSERVABLE_GAUGE: {
			auto ins_ =
    	observable_gauges[config->getName()] =
       	meter_->CreateDoubleObservableGauge(config->getName(), config->getDescription(), config->getUnit());
				guagesvec_.push_back(ins_);
				config->setId(guagesvec_.size() -1);
			}
			break;
		case INSTRUMENT_KIND_OBSERVABLE_UPDOWN_COUNTER:  {
			auto ins_=
			 observable_updown_counters[config->getName()] =
      	 meter_->CreateInt64ObservableUpDownCounter(config->getName(), config->getDescription(), config->getUnit());
				obupdownvec_.push_back(ins_);
				config->setId(obupdownvec_.size() -1);
			}
			break;
		case INSTRUMENT_KIND_OBSERVABLE_COUNTER: {
			auto ins_=
			 observable_counters[config->getName()] =
      	 meter_->CreateInt64ObservableCounter(config->getName(), config->getDescription(), config->getUnit());
			obcntrsvec_.push_back(ins_);
			config->setId(obcntrsvec_.size() -1);
		}
			break;
		default:
      throw std::runtime_error("Unsupported instrument type for: " + config->getName());
  	}
	}
	
	

  std::shared_ptr<InstrumentConfig> GetInstrument(const std::string &name) const
  {
    std::map<std::string, std::shared_ptr<InstrumentConfig>>::const_iterator it = instruments_.find(name);
    if (it == instruments_.end())
    {
      return 0;
    }

    return it->second;
  }

  std::vector<std::string> GetInstrumentNames() const
  {
    std::vector<std::string> names;
    std::map<std::string, std::shared_ptr<InstrumentConfig>>::const_iterator it;

    for (it = instruments_.begin(); it != instruments_.end(); ++it)
    {
      names.push_back(it->first);
    }

    return names;
  }

  const std::map<std::string,  std::shared_ptr<InstrumentConfig>> &GetInstruments() const
  {
    return instruments_;
  }

  std::string &GetName() 
  {
    return name_;
  }

  const std::string &GetVersion() const
  {
    return version_;
  }

  const std::string &GetSchemaUrl() const
  {
    return schema_url_;
  }
	void SetMeter(const opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Meter> &meter)
  {
    meter_ = meter;
  }

  const opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Meter> &GetMeter() const
  {
    return meter_;
  }
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Counter<std::uint64_t> > getCounter(int id) {
		return cntrsvec_[id];
	}
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::UpDownCounter<std::int64_t>> getUpDownCounter(int id) {
		return upcntrsvec_[id];
	}
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Histogram<double>>  getHistoCounter(int id) {
		return histvec_[id];
	}
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> getGuageCounter(int id) {
		return guagesvec_[id];
	}
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> getObsUpDownCounter(int id) {
		return obupdownvec_[id];
	}
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> getObsCounter(int id) {
		return obcntrsvec_[id];
	}

		

private:
  std::string name_;
  std::string version_;
  std::string schema_url_;
	opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Meter> meter_;
	std::shared_ptr<metrics_sdk::MeterProvider> provider_;
  std::map<std::string, std::shared_ptr<InstrumentConfig>> instruments_;

/* 
		you can get counter by name given the meter name and instrument name 
		but this is a long procedure 
		2 lookups 
*/
	std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Counter<std::uint64_t> > > u64_counters;
  std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::UpDownCounter<std::int64_t> > > i64_updown_counters;
  std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Histogram<double> > > double_histograms;
  std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> > observable_gauges;
  std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> > observable_updown_counters;
  std::map<std::string, opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument> > observable_counters;
/*
	we will design vectors to hold the shared instrument pointers 
	lookup will be based on the index so it will O(1) 
	this will be the regular method 

*/

	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Counter<std::uint64_t>>> cntrsvec_;
	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::UpDownCounter<std::int64_t>>> upcntrsvec_;
	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::Histogram<double>>> histvec_;
	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument>> guagesvec_;
	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument>> obupdownvec_;
	std::vector<opentelemetry::nostd::shared_ptr<opentelemetry::metrics::ObservableInstrument>> obcntrsvec_;

};

class SnxMeterGroup
{
public:
	SnxMeterGroup(const std::string name, std::shared_ptr<metrics_sdk::MeterProvider> prov) {
		name_ = name; provider_ = prov;
	}
  void AddMeter(std::shared_ptr<SnxMeter> meter)
  {
    if (meter->GetName().empty())
    {
      throw std::runtime_error("Meter name cannot be empty");
    }

    if (meters_.count(meter->GetName()) != 0)
    {
      throw std::runtime_error("Duplicate meter name: " + meter->GetName());
    }

    meters_[meter->GetName()] = meter;
		metersvec_.push_back(meter);
		
  }

  std::shared_ptr<SnxMeter> GetMeter(const std::string &name) const
  {
    std::map<std::string, std::shared_ptr<SnxMeter>>::const_iterator it = meters_.find(name);
    if (it == meters_.end())
    {
      return 0;
    }

    return it->second;
  }

  std::vector<std::string> GetMeterNames() const
  {
    std::vector<std::string> names;
    std::map<std::string, std::shared_ptr<SnxMeter>>::const_iterator it;

    for (it = meters_.begin(); it != meters_.end(); ++it)
    {
      names.push_back(it->first);
    }

    return names;
  }

  const std::map<std::string, std::shared_ptr<SnxMeter>> &GetMeters() const
  {
    return meters_;
  }
	std::shared_ptr<SnxMeter> getMeter(int id) {
		return metersvec_[id];
	}
	std::shared_ptr<metrics_sdk::MeterProvider> getProvider() {
		return provider_;
	}

private:
  std::map<std::string, std::shared_ptr<SnxMeter>> meters_;
	std::shared_ptr<metrics_sdk::MeterProvider> provider_;
	std::string name_;
	std::vector< std::shared_ptr<SnxMeter>> metersvec_;
};
class SentriMetricProvider {

private: 
	std::string tenant_name;
	std::string tenant_pfx_cur_ver;
	otlp::OtlpGrpcMetricExporterOptions exporter_options;
 	metrics_sdk::PeriodicExportingMetricReaderOptions reader_options;
	std::shared_ptr<metrics_sdk::MeterProvider> _shared_sdk_provider;
	std::shared_ptr<SnxMeterGroup> mg_;
	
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
	std::shared_ptr<SnxMeterGroup> getMeterGroup() {
		return mg_;
	}
	void setMeterGroup(std::shared_ptr<SnxMeterGroup> mg) {
		mg_ = mg;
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

#endif

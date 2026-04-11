// ABI-1-friendly OpenTelemetry C++ metrics example:
// - ObservableGauge
// - ObservableUpDownCounter
// - Histogram
//
// This example uses OTLP/gRPC exporter and should work with the
// older ABI-1-style metrics API where Gauge is observable-only.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <memory>
#include <thread>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <vector>
#include <nlohmann/json.hpp>

#include "snx_telemetry_internal.h"
#include "snx_telemetry.h"
#include "telemetry_counters.h"
#include "snx_telemetry_agg.hpp"
#include "main.h"



static std::atomic<int64_t> g_queue_depth{10};
static std::atomic<int64_t> g_queue_balance{100};

// ObservableGauge callback
static void QueueDepthCallback(metrics_api::ObserverResult result, void *state)
{
  auto *value = static_cast<std::atomic<int64_t> *>(state);
  auto observer =
      nostd::get<nostd::shared_ptr<metrics_api::ObserverResultT<int64_t>>>(result);

  if (observer)
  {
    observer->Observe(value->load(), {{"queue", "main"}});
  }
	std::cout << "Depth Callback\n";
}

// ObservableUpDownCounter callback
static void QueueBalanceCallback(metrics_api::ObserverResult result, void *state)
{
  auto *value = static_cast<std::atomic<int64_t> *>(state);
  auto observer =
      nostd::get<nostd::shared_ptr<metrics_api::ObserverResultT<int64_t>>>(result);

  if (observer)
  {
    observer->Observe(value->load(), {{"queue", "main"}});
  }
	std::cout << "Balance Callback\n";
}

char *gbl_tid;
static char gbl_pk_buf[512];
char *gbl_pkey;
char *gbl_endpoint;

void myHttp(int code, SentriLogProvider& log)
{
  auto logger = log.getLogger("http", "1.0.0");

  auto record = logger->CreateLogRecord();
  record->SetSeverity(opentelemetry::logs::Severity::kInfo);
	if ( code >= 200 && code < 400) {
  	record->SetBody("HTTP transaction succss");
	} else {
  	record->SetBody("HTTP transaction warning");
	}

  record->SetAttribute("log_type", "http");
  record->SetAttribute("http.request.method", "POST");
  record->SetAttribute("url.path", "/orders");
  record->SetAttribute("url.scheme", "https");
  record->SetAttribute("server.address", "api.example.com");
  record->SetAttribute("server.port", static_cast<int64_t>(443));
  record->SetAttribute("http.response.status_code", static_cast<int64_t>(code));
  record->SetAttribute("network.protocol.version", "1.1");
  record->SetAttribute("client.address", "10.20.30.40");
  record->SetAttribute("user_agent.original", "curl/8.5.0");
  record->SetAttribute("http.route", "/orders");
  record->SetAttribute("duration_ms", static_cast<int64_t>(42));

  logger->EmitLogRecord(std::move(record));
}
void  myDebug(char *msg, SentriLogProvider& log) {
  auto logger      = log.getLogger("debug", "1.0.0");
	auto record = logger->CreateLogRecord();
	record->SetSeverity(opentelemetry::logs::Severity::kDebug);
	record->SetBody(msg);
	record->SetAttribute("log_type", "debug");
	//record->SetAttribute("tenant_id", tid);
	logger->EmitLogRecord(std::move(record));
}
void  myAudit(char *msg, SentriLogProvider& log ) {
  auto logger      = log.getLogger("audit" , "1.0.0");
	auto record = logger->CreateLogRecord();
	record->SetSeverity(opentelemetry::logs::Severity::kInfo);
	record->SetBody(msg);
	record->SetAttribute("log_type", "audit");
	//record->SetAttribute("tenant_id", tid);
	logger->EmitLogRecord(std::move(record));
}
int http_array[24] = {
	200, 201, 202, 203, 204, 206,
	301, 302, 303, 304, 305, 306,
	400, 401, 402, 403, 404, 405,
	500, 501, 502, 503, 504, 505};
void create_logs(SentriLogProvider& log)
{
/*
  auto span        = get_tracer()->StartSpan("span 1");
  auto scoped_span = trace::Scope(get_tracer()->StartSpan("foo_library"));
  auto ctx         = span->GetContext();
*/
	const char*  dmsg = "dbg_msg";
	const char*  amsg = "audit_msg";
	char buffer[128];

/*
  auto logger      = get_logger();
	auto record = logger->CreateLogRecord();
	record->SetSeverity(opentelemetry::logs::Severity::kDebug);
	record->SetBody("simple cache miss message");
	record->SetAttribute("log_type", "audit");
	record->SetAttribute("tenant_id","pepsi");
	logger->EmitLogRecord(std::move(record));
*/


  //logger->Debug("body", ctx.trace_id(), ctx.span_id(), ctx.trace_flags());
	for (int i = 0; i <= 10 ;i++) {
		sprintf(buffer, "audit msg is :%s_%d", amsg,i);
		myAudit(buffer, log);
	}
	for (int i = 0; i <= 10 ;i++) {
		sprintf(buffer, "dmsg is :%s_%d", dmsg,i);
		myDebug(buffer, log);
	}
	
	for (int i = 0; i <= 23 ;i++) {
		myHttp(http_array[i], log);
	}
}

void sentri_time(std::ostringstream& date_fmt) {
    using namespace std::chrono;

    // Get current time_point and convert to time_t
    auto now   = system_clock::now();
    std::time_t tt = system_clock::to_time_t(now);

    // Break down to local calendar fields
    std::tm local_tm = *std::localtime(&tt);

    int year  = local_tm.tm_year + 1900;
    int month = local_tm.tm_mon + 1;   // 0–11 -> 1–12
    int day   = local_tm.tm_mday;      // 1–31
    int hour  = local_tm.tm_hour;      // 0–23

    date_fmt <<  std::put_time(&local_tm, "%Y-%m-%d") << '/' << hour;
		std::cout  << "hr is :" << date_fmt.str() << "\n" ;
}

void LogTask() {
	SentriLogProvider lp(gbl_tid, gbl_pkey, gbl_endpoint,10000);	
  while (true) {
		std::cout << "Will Create Logs Now" << "\n";
		create_logs(lp);
		std::this_thread::sleep_for(std::chrono::seconds(4));
	}
}
std::shared_ptr<SentriMetricProvider> InitMetrics() {
	std::shared_ptr<SnxMeterGroup> mg;

	
	auto mp = std::make_shared<SentriMetricProvider>(gbl_tid, gbl_pkey, gbl_endpoint, 9000);
	auto provider = mp->getProvider();
  try
  {
    mg = ReadMeterGroupConfig("telemetry.json", provider);
  }
  catch (const std::exception &ex)
  {
    std::cerr << "Error: " << ex.what() << std::endl;
    return NULL;
  }
	mp->setMeterGroup(mg);
	return mp;
	
}
void MetricTask(std::shared_ptr<SnxMeterGroup> mg, int id) {
	auto provider = mg->getProvider();

	telemetry_register_thread();		
	auto meter    = provider->GetMeter("abi1-metrics-demo", "1.0.0");
	auto queue_depth_gauge = meter->CreateInt64ObservableGauge(
									"queue.depth",
									"Current queue depth",
									"{items}");
	queue_depth_gauge->AddCallback(QueueDepthCallback, &g_queue_depth);

	// 2. ObservableUpDownCounter: async signed sum-style metric
	auto queue_balance_counter = meter->CreateInt64ObservableUpDownCounter(
									"queue.balance",
									"Signed queue balance reported asynchronously",
									"{items}");
	queue_balance_counter->AddCallback(QueueBalanceCallback, &g_queue_balance);

	// 3. Histogram: records many measured values over time
	auto request_latency = meter->CreateDoubleHistogram(
									"request.latency",
									"Request latency",
									"ms");
  while (true) {

		for (int i = 0; i < 12; ++i) {
						// Update the backing values that async callbacks will observe.
			g_queue_depth.store(10 + i);
			g_queue_balance.store(100 - (i * 3));

			// Record histogram samples.
			double latency_ms = 12.5 + (i * 4.0);
			request_latency->Record(latency_ms, {{"route", "/login"}, {"method", "POST"}},  opentelemetry::context::RuntimeContext::GetCurrent());

			std::cout << "Recorded latency=" << latency_ms
							<< "ms, queue.depth=" << g_queue_depth.load()
							<< ", queue.balance=" << g_queue_balance.load() << std::endl;

		}
		// Give the periodic reader time to export the last batch.
    ChangeMeterGroup(mg);
		std::this_thread::sleep_for(std::chrono::seconds(6));
	}


/*
	this is for the destructor
  queue_depth_gauge->RemoveCallback(QueueDepthCallback, &g_queue_depth);
  queue_balance_counter->RemoveCallback(QueueBalanceCallback, &g_queue_balance);
*/
}




bool IsObservableType(const std::string &type)
{
  return type == "observable_gauge" ||
         type == "observable_counter" ||
         type == "observable_updowncounter";
}

InstrumentKind ParseInstrumentKind(const std::string &type)
{
  if (type == "uint64_counter")
  {
    return INSTRUMENT_KIND_U64_COUNTER;
  }
  if (type == "int64_updowncounter")
  {
    return INSTRUMENT_KIND_I64_UPDOWN_COUNTER;
  }
  if (type == "double_histogram")
  {
    return INSTRUMENT_KIND_DOUBLE_HISTOGRAM;
  }
  if (type == "observable_gauge")
  {
    return INSTRUMENT_KIND_OBSERVABLE_GAUGE;
  }
  if (type == "observable_updowncounter")
  {
    return INSTRUMENT_KIND_OBSERVABLE_UPDOWN_COUNTER;
  }
  if (type == "observable_counter")
  {
    return INSTRUMENT_KIND_OBSERVABLE_COUNTER;
  }

  return INSTRUMENT_KIND_UNKNOWN;
}


std::shared_ptr<InstrumentConfig> ReadInstrumentConfig(const nlohmann::json &item, const std::string type,
                                      const std::string &meter_name)
{

  if (!item.is_object())
  {
    throw std::runtime_error("Instrument entry in meter '" + meter_name + "' is not an object");
  }

	auto config = std::make_shared<InstrumentConfig>(item.at("name").get<std::string>(), 
						item.value("description", ""), type,
						item.value("unit", ""),item.value("callback", ""));
	config->setKind(ParseInstrumentKind(config->getType()));

  if (IsObservableType(config->getType()))
  {
    if (config->getCallback().empty())
    {
      throw std::runtime_error("Observable instrument '" + config->getName() +
                               "' in meter '" + meter_name + "' requires a callback");
    }
  }
  else
  {
    if (!config->getCallback().empty())
    {
      throw std::runtime_error("Non-observable instrument '" + config->getName() +
                               "' in meter '" + meter_name + "' must not define a callback");
    }
  }

  return config;
}
void ReadInstrumentArray(const nlohmann::json &instruments_json,
                         const char *group_name,
                         std::string type,
                         std::shared_ptr<SnxMeter> meter)
{
  if (!instruments_json.contains(group_name))
  {
    return;
  }

  const nlohmann::json &group = instruments_json.at(group_name);
  if (!group.is_array())
  {
    throw std::runtime_error(std::string("Instrument group '") + group_name + "' must be an array");
  }

  std::size_t i;
  for (i = 0; i < group.size(); ++i)
  {
    auto instrument =
        ReadInstrumentConfig(group[i], type, meter->GetName());
    meter->AddInstrument(instrument);
  }
}


std::shared_ptr<SnxMeter> ReadMeterConfig(const nlohmann::json &meter_json, std::shared_ptr<metrics_sdk::MeterProvider> provider)
{
  if (!meter_json.is_object())
  {
    throw std::runtime_error("Meter entry is not an object");
  }

  std::string meter_name = meter_json.at("name").get<std::string>();
  std::string version = meter_json.value("version", "");
  std::string schema_url = meter_json.value("schema_url", "");

	auto meter = std::make_shared<SnxMeter>(meter_name, version, schema_url, provider);

  if (!meter_json.contains("instruments") || !meter_json.at("instruments").is_array())
  {
    throw std::runtime_error("Meter '" + meter_name + "' must contain an 'instruments' array");
  }

/*
  const nlohmann::json &instruments_json = meter_json.at("instruments");
  std::size_t i;

  for (i = 0; i < instruments_json.size(); ++i)
  {
    auto instrument = ReadInstrumentConfig(instruments_json[i], meter_name);
    meter->AddInstrument(instrument);
  }
*/
	const nlohmann::json &instruments_json = meter_json.at("instruments");

  ReadInstrumentArray(instruments_json, "u64_counters",
                      "uint64_counter", meter);

  ReadInstrumentArray(instruments_json, "updown_counters",
                      "int64_updowncounter", meter);

  ReadInstrumentArray(instruments_json, "double_histograms",
                      "double_histogram", meter);

  ReadInstrumentArray(instruments_json, "observable_gauges",
                      "observable_gauge", meter);

  ReadInstrumentArray(instruments_json, "observable_updown_counters",
                      "observable_updowncounter", meter);

  ReadInstrumentArray(instruments_json, "observable_counters",
                      "observable_counter", meter);

  return meter;
}

std::shared_ptr<SnxMeterGroup> ReadMeterGroupConfig(const std::string &file_path, std::shared_ptr<metrics_sdk::MeterProvider> provider)
{
  std::ifstream input(file_path.c_str());
  if (!input)
  {
    throw std::runtime_error("Failed to open JSON file: " + file_path);
  }

  nlohmann::json root;
  input >> root;

  if (!root.is_object())
  {
    throw std::runtime_error("Top-level JSON must be an object");
  }

  if (!root.contains("meters") || !root.at("meters").is_array())
  {
    throw std::runtime_error("Top-level JSON must contain a 'meters' array");
  }

  auto group = std::make_shared<SnxMeterGroup>(file_path, provider);;
  const nlohmann::json &meters_json = root.at("meters");
  std::size_t i;

  for (i = 0; i < meters_json.size(); ++i)
  {
    auto meter = ReadMeterConfig(meters_json[i], provider);
    group->AddMeter(meter);
  }

  return group;
}
int gbl_latency_ms;
void ChangeMeterGroup(std::shared_ptr<SnxMeterGroup>  group)
{
  std::vector<std::string> meter_names = group->GetMeterNames();
  std::size_t i;

  for (i = 0; i < meter_names.size(); ++i)
  {
    std::shared_ptr<SnxMeter> meter = group->GetMeter(meter_names[i]);
    if (meter == 0)
    {
      continue;
    }

    std::cout << "Meter name      : " << meter->GetName() << "\n";
    std::cout << "Meter version   : " << meter->GetVersion() << "\n";
    std::cout << "Meter schema_url: " << meter->GetSchemaUrl() << "\n";

    std::vector<std::string> instrument_names = meter->GetInstrumentNames();
    std::size_t j;

    for (j = 0; j < instrument_names.size(); ++j)
    {
      std::shared_ptr<InstrumentConfig>instrument = meter->GetInstrument(instrument_names[j]);
      if (instrument == 0)
      {
        continue;
      }

			switch (instrument->getKind()) {
			
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_I64_UPDOWN_COUNTER: {
					auto cntr_ = meter->getUpDownCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_DOUBLE_HISTOGRAM: {
					auto cntr_ = meter->getHistoCounter(instrument->getId())	;
					cntr_->Record(gbl_latency_ms+1, {{"route", "/login"}, {"method", "POST"}},  opentelemetry::context::RuntimeContext::GetCurrent());
					gbl_latency_ms++;
					//cntr_->Add(1);
				}
				break;
/*
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
*/
			
			}
    }

    std::cout << "Changed Meter Parameters\n";
  }
}
void PrintMeterGroup(std::shared_ptr<SnxMeterGroup>  group)
{
  std::vector<std::string> meter_names = group->GetMeterNames();
  std::size_t i;

  for (i = 0; i < meter_names.size(); ++i)
  {
    std::shared_ptr<SnxMeter> meter = group->GetMeter(meter_names[i]);
    if (meter == 0)
    {
      continue;
    }

    std::cout << "Meter name      : " << meter->GetName() << "\n";
    std::cout << "Meter version   : " << meter->GetVersion() << "\n";
    std::cout << "Meter schema_url: " << meter->GetSchemaUrl() << "\n";

    std::vector<std::string> instrument_names = meter->GetInstrumentNames();
    std::size_t j;

    for (j = 0; j < instrument_names.size(); ++j)
    {
      std::shared_ptr<InstrumentConfig>instrument = meter->GetInstrument(instrument_names[j]);
      if (instrument == 0)
      {
        continue;
      }

      std::cout << "  Instrument name        : " << instrument->getName() << "\n";
      std::cout << "  Instrument description : " << instrument->getDescription() << "\n";
      std::cout << "  Instrument type        : " << instrument->getType() << "\n";
      std::cout << "  Instrument unit        : " << instrument->getUnit() << "\n";
      std::cout << "  Instrument callback    : " << instrument->getCallback() << "\n";
      std::cout << "  Instrument Kind    : " << instrument->getKind() << "\n";
			switch (instrument->getKind()) {
			
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_I64_UPDOWN_COUNTER: {
					auto cntr_ = meter->getUpDownCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_DOUBLE_HISTOGRAM: {
					auto cntr_ = meter->getHistoCounter(instrument->getId())	;
					cntr_->Record(gbl_latency_ms+1, {{"route", "/login"}, {"method", "POST"}},  opentelemetry::context::RuntimeContext::GetCurrent());
					gbl_latency_ms++;
					//cntr_->Add(1);
				}
				break;
/*
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
				case INSTRUMENT_KIND_U64_COUNTER: {
					auto cntr_ = meter->getCounter(instrument->getId())	;
					cntr_->Add(1);
				}
				break;
*/
			
			}
    }

    std::cout << "\n";
  }
}


int main(int argc, char *argv[])
{
	std::ostringstream  df;
	const char *st;
	
	sentri_time(df);
	st = df.str().c_str();
	if (argc < 3) {
		printf ("usage : otel_standalone_client <otlp-server:port> tenant-name version-count");
		exit(0);
	}
  if (argc > 1)
  {
    gbl_endpoint = argv[1];
    if (argc > 2)
    {
			gbl_tid = argv[2];
			printf ("tenant [%s]  for metrics-Log test\n", gbl_tid);
    }
		
		if (argc > 3) {
			sprintf(gbl_pk_buf, "%s/log-version=%s/" ,gbl_tid, argv[3]);
		} else {
			sprintf(gbl_pk_buf, "%s/log-version=%s/" ,gbl_tid, "0.0.1");
		}
		gbl_pkey = &gbl_pk_buf[0];
	  printf ("s3 pfx [%s]  for S3 upload test\n", gbl_pkey);
		
  }
	auto mp = InitMetrics();
	int  max_threads = 16;
	int cur_threads = 16;
	TelemetryAggregator tagg(cur_threads, mp);
	std::vector<std::thread> mt_threads;

	for (auto i = 0; i < cur_threads; i++) {
		//std::thread t1(MetricTask, mp->getMeterGroup(), i);
		mt_threads.emplace_back(MetricTask, mp->getMeterGroup(), i);
	}
  std::thread t2(LogTask);

  while (true) {
     std::cout << "Main thread: running forever\n";
     std::this_thread::sleep_for(std::chrono::seconds(100));
  }

	for (auto& t : mt_threads) {
		if (t.joinable()) {
      t.join();
    }
  }
  t2.join();
  return 0;
}


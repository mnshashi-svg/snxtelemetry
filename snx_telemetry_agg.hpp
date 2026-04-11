#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "telemetry_counters.h"

class TelemetryAggregator
{
public:
  TelemetryAggregator(int thread_count, std::shared_ptr<SentriMetricProvider> mp)
  {
		EnsurePrevSnapshots(thread_count);
		mp_ = mp;
  }

  void AggregateAndExport()
  {
    const TelemetryCounters * const *registered = telemetry_get_registered_counters();
    const std::size_t thread_count = telemetry_get_registered_count();

    if (registered == nullptr || thread_count == 0)
    {
      return;
    }

	
    //EnsurePrevSnapshots(thread_count);
    AggregateU64(registered, thread_count);
    AggregateI64(registered, thread_count);
  }

private:
  void EnsurePrevSnapshots(std::size_t thread_count)
  {
		TelemetryCounters *prev_snapshots_ = new TelemetryCounters[thread_count]();
  }


  static std::uint64_t LoadU64AtOffset(const TelemetryCounters *base, std::size_t offset)
  {
    const std::atomic<std::uint64_t> *p =
        reinterpret_cast<const std::atomic<std::uint64_t> *>(
            reinterpret_cast<const char *>(base) + offset);
    return p->load(std::memory_order_relaxed);
  }

  static void StoreU64AtOffset(TelemetryCounters *base,
                               std::size_t offset,
                               std::uint64_t value)
  {
    std::atomic<std::uint64_t> *p =
        reinterpret_cast<std::atomic<std::uint64_t> *>(
            reinterpret_cast<char *>(base) + offset);
    p->store(value, std::memory_order_relaxed);
  }
  static void StoreI64AtOffset(TelemetryCounters *base,
                               std::size_t offset,
                               std::int64_t value)
  {
    std::atomic<std::int64_t> *p =
        reinterpret_cast<std::atomic<std::int64_t> *>(
            reinterpret_cast<char *>(base) + offset);
    p->store(value, std::memory_order_relaxed);
  }

  static std::int64_t LoadI64AtOffset(const TelemetryCounters *base, std::size_t offset)
  {
    const std::atomic<std::int64_t> *p =
        reinterpret_cast<const std::atomic<std::int64_t> *>(
            reinterpret_cast<const char *>(base) + offset);
    return p->load(std::memory_order_relaxed);
  }

  void AggregateU64(const TelemetryCounters * const *registered, std::size_t thread_count)
  {
    const TelemetryCounterDesc *desc = telemetry_get_u64_counter_desc();
    const std::size_t desc_count = telemetry_get_u64_counter_desc_count();
		int meter_index = -1;
		int instrument_index = 0;

		/* for every counter */
    for (std::size_t d = 0; d < desc_count; ++d)
    {
			instrument_index = desc[d].index;
			
			if (instrument_index == 0) {
				meter_index++;
			}
      std::uint64_t total_delta = 0;

			/* for every thread */

      for (std::size_t t = 0; t < thread_count; ++t)
      {
        const std::uint64_t current_value =
            LoadU64AtOffset(registered[t], desc[d].offset);
        const std::uint64_t previous_value =
            LoadU64AtOffset(&prev_snapshots_[t], desc[d].offset);

        if (current_value > previous_value)
        {
          total_delta += (current_value - previous_value);
          StoreU64AtOffset(&prev_snapshots_[t], desc[d].offset, current_value);
        }
      }

      if (total_delta > 0)
      {
        ExportU64CounterDelta(meter_index, instrument_index, total_delta);
      }
    }
  }

  void AggregateI64(const TelemetryCounters * const *registered, std::size_t thread_count)
  {
    const TelemetryCounterDesc *desc = telemetry_get_i64_updown_desc();
    const std::size_t desc_count = telemetry_get_i64_updown_desc_count();
		int meter_index = -1;
		int instrument_index = 0;

    for (std::size_t d = 0; d < desc_count; ++d)
    {
      std::int64_t total_current = 0;
			instrument_index = desc[d].index;
			if (instrument_index == 0) {
				meter_index++;
			}
      std::int64_t cur_delta = 0;
      for (std::size_t t = 0; t < thread_count; ++t)
      {
        const std::int64_t current_value =
            LoadI64AtOffset(registered[t], desc[d].offset);
        const std::int64_t previous_value =
            LoadI64AtOffset(&prev_snapshots_[t], desc[d].offset);
        if (current_value != previous_value) {
          cur_delta +=  (current_value - previous_value);
          StoreI64AtOffset(&prev_snapshots_[t], desc[d].offset, current_value);
				}
				
      }
			if (cur_delta != 0)  {
      	ExportI64UpDownCurrent(meter_index, instrument_index, cur_delta);
			}
    }
  }

  void ExportU64CounterDelta(int Mid, int Iid, std::uint64_t delta)
  {
		auto mg = mp_->getMeterGroup();
		auto meter = mg->getMeter(Mid);
		auto instrument = meter->getCounter(Iid);
		instrument->Add(delta);
		
  }

  void ExportI64UpDownCurrent(int Mid, int Iid, std::int64_t delta)
  {

		
		auto mg = mp_->getMeterGroup();
		auto meter = mg->getMeter(Mid);
		auto instrument = meter->getCounter(Iid);
		instrument->Add(delta);
  }

private:
  std::vector<TelemetryCounters> prev_snapshots_;
	std::shared_ptr<SentriMetricProvider>  mp_;
		
};


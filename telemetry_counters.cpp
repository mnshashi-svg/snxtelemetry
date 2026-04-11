#include "telemetry_counters.h"

#include <cstdlib>
#include <mutex>
#include <vector>

thread_local TelemetryCounters *tls_telemetry_counters = nullptr;

namespace
{
std::vector<TelemetryCounters *> g_registered_counters;
std::mutex g_registered_mutex;

const TelemetryCounterDesc g_u64_counter_desc[] =
{
    { "app_metrics", "requests_total", 0, offsetof(TelemetryCounters, app_metrics.requests_total) },
    { "app_metrics", "error_total", 1, offsetof(TelemetryCounters, app_metrics.error_total) },
    { "app_metrics", "login_total", 2, offsetof(TelemetryCounters, app_metrics.login_total) },
    { "db_metrics", "db_requests_total", 0, offsetof(TelemetryCounters, db_metrics.db_requests_total) },
    { "db_metrics", "db_errors_total", 1, offsetof(TelemetryCounters, db_metrics.db_errors_total) },
    { "db_metrics", "db_commits_total", 2, offsetof(TelemetryCounters, db_metrics.db_commits_total) },
};

const TelemetryCounterDesc g_i64_updown_desc[] =
{
    { "app_metrics", "active_sessions", 0, offsetof(TelemetryCounters, app_metrics.active_sessions) },
    { "app_metrics", "inflight_requests", 1, offsetof(TelemetryCounters, app_metrics.inflight_requests) },
    { "db_metrics", "db_active_connections", 0, offsetof(TelemetryCounters, db_metrics.db_active_connections) },
    { "db_metrics", "db_inflight_queries", 1, offsetof(TelemetryCounters, db_metrics.db_inflight_queries) },
};
}

void telemetry_register_thread()
{
    if (tls_telemetry_counters != nullptr)
    {
        return;
    }

    tls_telemetry_counters = new TelemetryCounters();

    {
        std::lock_guard<std::mutex> lock(g_registered_mutex);
        g_registered_counters.push_back(tls_telemetry_counters);
    }
}

const TelemetryCounters * const *telemetry_get_registered_counters()
{
    return g_registered_counters.empty() ? nullptr :
           const_cast<const TelemetryCounters * const *>(g_registered_counters.data());
}

std::size_t telemetry_get_registered_count()
{
    std::lock_guard<std::mutex> lock(g_registered_mutex);
    return g_registered_counters.size();
}

const TelemetryCounterDesc *telemetry_get_u64_counter_desc()
{
    return g_u64_counter_desc;
}

std::size_t telemetry_get_u64_counter_desc_count()
{
    return sizeof(g_u64_counter_desc) / sizeof(g_u64_counter_desc[0]);
}

const TelemetryCounterDesc *telemetry_get_i64_updown_desc()
{
    return g_i64_updown_desc;
}

std::size_t telemetry_get_i64_updown_desc_count()
{
    return sizeof(g_i64_updown_desc) / sizeof(g_i64_updown_desc[0]);
}

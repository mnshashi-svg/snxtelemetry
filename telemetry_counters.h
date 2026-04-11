#ifndef TELEMETRY_COUNTERS_H
#define TELEMETRY_COUNTERS_H

#include <atomic>
#include <cstddef>
#include <cstdint>

/* Auto-generated from telemetry.json. Do not edit manually. */

struct AppMetricsCounters
{
    /* requests_total : Total requests (index=0) */
    std::atomic<std::uint64_t> requests_total;
    /* error_total : Total errors (index=1) */
    std::atomic<std::uint64_t> error_total;
    /* login_total : Total login requests (index=2) */
    std::atomic<std::uint64_t> login_total;
    /* active_sessions : Current active sessions (index=0) */
    std::atomic<std::int64_t> active_sessions;
    /* inflight_requests : Current inflight requests (index=1) */
    std::atomic<std::int64_t> inflight_requests;
};

struct DbMetricsCounters
{
    /* db_requests_total : Total DB requests (index=0) */
    std::atomic<std::uint64_t> db_requests_total;
    /* db_errors_total : Total DB errors (index=1) */
    std::atomic<std::uint64_t> db_errors_total;
    /* db_commits_total : Total DB commits (index=2) */
    std::atomic<std::uint64_t> db_commits_total;
    /* db_active_connections : Current DB active connections (index=0) */
    std::atomic<std::int64_t> db_active_connections;
    /* db_inflight_queries : Current inflight DB queries (index=1) */
    std::atomic<std::int64_t> db_inflight_queries;
};

struct TelemetryCounters
{
    AppMetricsCounters app_metrics;
    DbMetricsCounters db_metrics;
};

struct TelemetryCounterDesc
{
    const char *meter_name;
    const char *counter_name;
    int index;
    std::size_t offset;
};

extern thread_local TelemetryCounters *tls_telemetry_counters;

void telemetry_register_thread();
const TelemetryCounters * const *telemetry_get_registered_counters();
std::size_t telemetry_get_registered_count();

const TelemetryCounterDesc *telemetry_get_u64_counter_desc();
std::size_t telemetry_get_u64_counter_desc_count();
const TelemetryCounterDesc *telemetry_get_i64_updown_desc();
std::size_t telemetry_get_i64_updown_desc_count();

/* Field aliases for short macro calls */
#define cntr_requests_total app_metrics.requests_total
#define cntr_error_total app_metrics.error_total
#define cntr_login_total app_metrics.login_total
#define cntr_active_sessions app_metrics.active_sessions
#define cntr_inflight_requests app_metrics.inflight_requests
#define cntr_db_requests_total db_metrics.db_requests_total
#define cntr_db_errors_total db_metrics.db_errors_total
#define cntr_db_commits_total db_metrics.db_commits_total
#define cntr_db_active_connections db_metrics.db_active_connections
#define cntr_db_inflight_queries db_metrics.db_inflight_queries

#define OTEL_INC(field) \
    do { \
        tls_telemetry_counters->field.fetch_add(1, std::memory_order_relaxed); \
    } while (0)

#define OTEL_DEC(field) \
    do { \
        tls_telemetry_counters->field.fetch_sub(1, std::memory_order_relaxed); \
    } while (0)

#define OTEL_ADD(field, value) \
    do { \
        tls_telemetry_counters->field.fetch_add((value), std::memory_order_relaxed); \
    } while (0)

#endif

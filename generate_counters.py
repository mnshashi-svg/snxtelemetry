import json
import re
import sys


def to_identifier(name):
    s = re.sub(r"[^a-zA-Z0-9_]", "_", name)
    if not s:
        s = "unnamed"
    if s[0].isdigit():
        s = "_" + s
    return s


def to_struct_name(name):
    parts = re.split(r"[^a-zA-Z0-9]+", name)
    parts = [p for p in parts if p]
    if not parts:
        return "UnnamedMeterCounters"
    return "".join(p[:1].upper() + p[1:] for p in parts) + "Counters"


def load_json(path):
    with open(path, "r") as f:
        return json.load(f)


def generate_header(data, out_path):
    meters = data.get("meters", [])

    lines = []
    lines.append("#ifndef TELEMETRY_COUNTERS_H")
    lines.append("#define TELEMETRY_COUNTERS_H")
    lines.append("")
    lines.append("#include <atomic>")
    lines.append("#include <cstddef>")
    lines.append("#include <cstdint>")
    lines.append("")
    lines.append("/* Auto-generated from telemetry.json. Do not edit manually. */")
    lines.append("")

    meter_info = []
    field_aliases = []

    for meter in meters:
        meter_name = meter["name"]
        meter_field_name = to_identifier(meter_name)
        struct_name = to_struct_name(meter_name)
        meter_info.append((meter_field_name, struct_name))

        instruments = meter.get("instruments", {})
        u64_counters = instruments.get("u64_counters", [])
        updown_counters = instruments.get("updown_counters", [])

        lines.append("struct " + struct_name)
        lines.append("{")

        has_fields = False

        for item in u64_counters:
            field_name = to_identifier(item["name"])
            desc = item.get("description", "")
            index = item.get("index", -1)
            if desc or index >= 0:
                lines.append("    /* " + field_name + " : " + desc + " (index=" + str(index) + ") */")
            lines.append("    std::atomic<std::uint64_t> " + field_name + ";")
            field_aliases.append(("cntr_" + field_name, meter_field_name + "." + field_name))
            has_fields = True

        for item in updown_counters:
            field_name = to_identifier(item["name"])
            desc = item.get("description", "")
            index = item.get("index", -1)
            if desc or index >= 0:
                lines.append("    /* " + field_name + " : " + desc + " (index=" + str(index) + ") */")
            lines.append("    std::atomic<std::int64_t> " + field_name + ";")
            field_aliases.append(("cntr_" + field_name, meter_field_name + "." + field_name))
            has_fields = True

        if not has_fields:
            lines.append("    int unused;")

        lines.append("};")
        lines.append("")

    lines.append("struct TelemetryCounters")
    lines.append("{")
    if meter_info:
        for meter_field_name, struct_name in meter_info:
            lines.append("    " + struct_name + " " + meter_field_name + ";")
    else:
        lines.append("    int unused;")
    lines.append("};")
    lines.append("")

    lines.append("struct TelemetryCounterDesc")
    lines.append("{")
    lines.append("    const char *meter_name;")
    lines.append("    const char *counter_name;")
    lines.append("    int index;")
    lines.append("    std::size_t offset;")
    lines.append("};")
    lines.append("")

    lines.append("extern thread_local TelemetryCounters *tls_telemetry_counters;")
    lines.append("")
    lines.append("void telemetry_register_thread();")
    lines.append("const TelemetryCounters * const *telemetry_get_registered_counters();")
    lines.append("std::size_t telemetry_get_registered_count();")
    lines.append("")
    lines.append("const TelemetryCounterDesc *telemetry_get_u64_counter_desc();")
    lines.append("std::size_t telemetry_get_u64_counter_desc_count();")
    lines.append("const TelemetryCounterDesc *telemetry_get_i64_updown_desc();")
    lines.append("std::size_t telemetry_get_i64_updown_desc_count();")
    lines.append("")

    lines.append("/* Field aliases for short macro calls */")
    for alias_name, alias_value in field_aliases:
        lines.append("#define " + alias_name + " " + alias_value)
    lines.append("")

    lines.append("#define OTEL_INC(field) \\")
    lines.append("    do { \\")
    lines.append("        tls_telemetry_counters->field.fetch_add(1, std::memory_order_relaxed); \\")
    lines.append("    } while (0)")
    lines.append("")

    lines.append("#define OTEL_DEC(field) \\")
    lines.append("    do { \\")
    lines.append("        tls_telemetry_counters->field.fetch_sub(1, std::memory_order_relaxed); \\")
    lines.append("    } while (0)")
    lines.append("")

    lines.append("#define OTEL_ADD(field, value) \\")
    lines.append("    do { \\")
    lines.append("        tls_telemetry_counters->field.fetch_add((value), std::memory_order_relaxed); \\")
    lines.append("    } while (0)")
    lines.append("")
    lines.append("#endif")

    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")


def generate_source(data, out_path, header_name):
    meters = data.get("meters", [])

    u64_desc = []
    i64_desc = []

    for meter in meters:
        meter_name = meter["name"]
        meter_field_name = to_identifier(meter_name)
        instruments = meter.get("instruments", {})

        for item in instruments.get("u64_counters", []):
            field_name = to_identifier(item["name"])
            index = item.get("index", -1)
            u64_desc.append((meter_name, field_name, index, meter_field_name, field_name))

        for item in instruments.get("updown_counters", []):
            field_name = to_identifier(item["name"])
            index = item.get("index", -1)
            i64_desc.append((meter_name, field_name, index, meter_field_name, field_name))

    lines = []
    lines.append('#include "' + header_name + '"')
    lines.append("")
    lines.append("#include <cstdlib>")
    lines.append("#include <mutex>")
    lines.append("#include <vector>")
    lines.append("")
    lines.append("thread_local TelemetryCounters *tls_telemetry_counters = nullptr;")
    lines.append("")
    lines.append("namespace")
    lines.append("{")
    lines.append("std::vector<TelemetryCounters *> g_registered_counters;")
    lines.append("std::mutex g_registered_mutex;")
    lines.append("")
    lines.append("const TelemetryCounterDesc g_u64_counter_desc[] =")
    lines.append("{")
    for meter_name, counter_name, index, meter_field, field_name in u64_desc:
        lines.append('    { "' + meter_name + '", "' + counter_name + '", ' + str(index) +
                     ', offsetof(TelemetryCounters, ' + meter_field + "." + field_name + ") },")
    lines.append("};")
    lines.append("")
    lines.append("const TelemetryCounterDesc g_i64_updown_desc[] =")
    lines.append("{")
    for meter_name, counter_name, index, meter_field, field_name in i64_desc:
        lines.append('    { "' + meter_name + '", "' + counter_name + '", ' + str(index) +
                     ', offsetof(TelemetryCounters, ' + meter_field + "." + field_name + ") },")
    lines.append("};")
    lines.append("}")
    lines.append("")

    lines.append("void telemetry_register_thread()")
    lines.append("{")
    lines.append("    if (tls_telemetry_counters != nullptr)")
    lines.append("    {")
    lines.append("        return;")
    lines.append("    }")
    lines.append("")
    lines.append("    tls_telemetry_counters = new TelemetryCounters();")
    lines.append("")
    lines.append("    {")
    lines.append("        std::lock_guard<std::mutex> lock(g_registered_mutex);")
    lines.append("        g_registered_counters.push_back(tls_telemetry_counters);")
    lines.append("    }")
    lines.append("}")
    lines.append("")

    lines.append("const TelemetryCounters * const *telemetry_get_registered_counters()")
    lines.append("{")
    lines.append("    return g_registered_counters.empty() ? nullptr :")
    lines.append("           const_cast<const TelemetryCounters * const *>(g_registered_counters.data());")
    lines.append("}")
    lines.append("")

    lines.append("std::size_t telemetry_get_registered_count()")
    lines.append("{")
    lines.append("    std::lock_guard<std::mutex> lock(g_registered_mutex);")
    lines.append("    return g_registered_counters.size();")
    lines.append("}")
    lines.append("")

    lines.append("const TelemetryCounterDesc *telemetry_get_u64_counter_desc()")
    lines.append("{")
    lines.append("    return g_u64_counter_desc;")
    lines.append("}")
    lines.append("")

    lines.append("std::size_t telemetry_get_u64_counter_desc_count()")
    lines.append("{")
    lines.append("    return sizeof(g_u64_counter_desc) / sizeof(g_u64_counter_desc[0]);")
    lines.append("}")
    lines.append("")

    lines.append("const TelemetryCounterDesc *telemetry_get_i64_updown_desc()")
    lines.append("{")
    lines.append("    return g_i64_updown_desc;")
    lines.append("}")
    lines.append("")

    lines.append("std::size_t telemetry_get_i64_updown_desc_count()")
    lines.append("{")
    lines.append("    return sizeof(g_i64_updown_desc) / sizeof(g_i64_updown_desc[0]);")
    lines.append("}")

    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    if len(sys.argv) != 4:
        print("Usage: python3 generate_counters.py telemetry.json telemetry_counters.h telemetry_counters.cpp")
        sys.exit(1)

    json_path = sys.argv[1]
    header_path = sys.argv[2]
    source_path = sys.argv[3]

    data = load_json(json_path)
    generate_header(data, header_path)
    generate_source(data, source_path, header_path.split("/")[-1].split("\\")[-1])


if __name__ == "__main__":
    main()


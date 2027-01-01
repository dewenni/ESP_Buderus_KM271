"""Build the browser's KM271 lookup tables from the firmware dictionaries."""
import json
from pathlib import Path
import re


def dictionaries(header, decoder):
    def arrays(namespace):
        section = header.split("namespace " + namespace + " {", 1)[1].split("}; // namespace", 1)[0]
        rows = {}
        for name, body in re.findall(r"const char \*(\w+)\[.*?\]\s*=\s*(\{[^;]+\});", section):
            # These dictionaries contain only nested arrays of quoted strings.
            data = re.sub(r",\s*}", "}", body).replace("{", "[").replace("}", "]")
            pair = json.loads(data)
            if len(pair) != 2 or name in rows:
                raise ValueError(f"Expected a unique DE/EN pair for {namespace}::{name}")
            rows[name] = pair
        if not rows or len(rows) != section.count("constexpr const char"):
            raise ValueError(f"Incomplete KM271 dictionary: {namespace}")
        return rows

    topics = arrays("KM_CFG_TOPIC")
    status = arrays("KM_STAT_TOPIC")
    strings = arrays("MQTT_MSG")
    options = arrays("KM_CFG_ARRAY")
    # Keep enum translations scoped to their field. E.g. 'off' can mean
    # either 'Abschalt' (reduction mode) or 'Aus' (switch).
    groups = {
        "OPMODE": "OPMODE", "SOLAR_OPMODE": "OPMODE", "SCREEN": "SCREEN",
        "REDUCTION_MODE": "REDUCT_MODE", "SUMMER_THRESHOLD": "SUMMER",
        "SWITCH_ON_TEMP": "SWITCH_ON_TEMP", "HEATING_SYSTEM": "HEATING_SYSTEM",
        "REMOTECTRL": "ON_OFF", "WW_PROCESSING": "ON_OFF", "WW_PRIO": "ON_OFF",
        "SOLAR_ENABLE": "ON_OFF", "BUILDING_TYP": "BUILDING_TYPE",
        "WW_CIRCULATION": "CIRC_INTERVAL", "BURNER_TYP": "BURNER_TYPE",
        "EXHAUST_THRESHOLD": "EXHAUST_GAS_THRESHOLD", "PROGRAM": "HC_PROGRAM",
        "WW_OPMODE": "OPMODE",
    }
    values = {}
    config = []
    for name, pair in topics.items():
        group = groups.get(re.sub(r"^HC[12]_", "", name))
        if group:
            de, en = options[group]
            if len(de) != len(en):
                raise ValueError(f"Incomplete KM271 values: {group}")
            values[group] = [[a, b] for a, b in zip(de, en) if a != b]
            config.append([*pair, group])
        elif re.fullmatch(r"HC[12]_TIMER\d\d", name):
            config.append([re.sub("(?i)timer", "T", key) for key in pair])
        else:
            config.append(pair)
    # Reuse the existing status labels for registers with exactly one value.
    # Bitfields representing multiple topics need a collective name in the UI.
    registers = {}
    for block in re.split(r"\bcase 0x", decoder)[1:]:
        fields = set(re.findall(r"KM_STAT_TOPIC::(\w+)\[", block.split("break;", 1)[0]))
        if len(fields) == 1 and block[4:5] == ":":
            registers[block[:4].upper()] = list(status).index(fields.pop())
    return {
        "registers": registers, "Status": list(status.values()), "Config": config, "values": values,
        "timer": [strings[key] for key in ("MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN", "ON", "OFF")],
        "units": [strings[key] for key in ("DAYS", "HOURS", "SECONDS_PER_DAY")],
    }


def render(root):
    decoder = (root / "src/km271.cpp").read_text(encoding="utf-8").split("void parseInfo(const uint8_t *data, int len) {", 1)[1]
    data = dictionaries((root / "include/language.h").read_text(encoding="utf-8"), decoder)
    return "// Generated from include/language.h and src/km271.cpp\nconst km271LogText = " + json.dumps(
        data, ensure_ascii=False, separators=(",", ":")) + ";\n"


if __name__ == "__main__":
    # Host tests run before PlatformIO and do not need a generated source file.
    print(render(Path(__file__).resolve().parents[1]), end="")
else:
    Import("env")
    project = Path(env["PROJECT_DIR"])
    target = project / "web/js/km271_log.generated.js"
    content = render(project).encode("utf-8")
    if not target.exists() or target.read_bytes() != content:
        target.write_bytes(content)

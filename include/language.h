#pragma once
#include <config.h>

#define MAX_LANG 2 // increase if you add more languages

#ifndef MYLOG_LEVEL
#define MYLOG_LEVEL = ESP_LOG_INFO
#endif

namespace LANG {
inline constexpr const char *CODE[] = {"de", "en"};
};

// ======================================================================================
// mqtt messages : texts that are used for mqtt messages from KM271
// ======================================================================================
namespace WEB_TXT {
inline constexpr const char *AUTOMATIC[] = {"Automatik", "Automatic"};
inline constexpr const char *MANUAL[] = {"Handbetrieb", "Manual"};
inline constexpr const char *DAY[] = {"Tag", "Day"};
inline constexpr const char *NIGHT[] = {"Nacht", "Night"};
inline constexpr const char *SUMMER[] = {"Sommer", "Summer"};
inline constexpr const char *WINTER[] = {"Winter", "Winter"};
inline constexpr const char *ON[] = {"EIN", "ON"};
inline constexpr const char *OFF[] = {"AUS", "OFF"};
inline constexpr const char *OK[] = {"OK", "OK"};
inline constexpr const char *ERROR[] = {"FEHLER", "ERROR"};
inline constexpr const char *MAN_DAY[] = {"Handbetrieb: Tag", "Manual: Day"};
inline constexpr const char *MAN_NIGHT[] = {"Handbetrieb: Nacht", "Manual: Night"};
inline constexpr const char *ACTIVE[] = {"aktiv", "active"};
inline constexpr const char *INACTIVE[] = {"inaktiv", "inactive"};
inline constexpr const char *FULL_DUPLEX[] = {"Vollduplex", "Full-Duplex"};
inline constexpr const char *CONNECTED[] = {"verbunden", "connected"};
inline constexpr const char *CONNECTING[] = {"Verbinde...", "Connecting..."};
inline constexpr const char *NOT_CONNECTED[] = {"nicht verbunden", "not connected"};
}; // namespace WEB_TXT

// ======================================================================================
// mqtt commands : texts that are used as topics for KM271 commands
// ======================================================================================
namespace MQTT_CMD {
inline constexpr const char *RESTART[MAX_LANG] = {"/cmd/restart", "/cmd/restart"};
inline constexpr const char *SERVICE[MAX_LANG] = {"/cmd/service", "/cmd/service"};
inline constexpr const char *SIMDATA[MAX_LANG] = {"/cmd/simdata", "/cmd/simdata"};
inline constexpr const char *DEBUG[MAX_LANG] = {"/cmd/debug", "/cmd/debug"};
inline constexpr const char *SET_DEBUG_FLT[MAX_LANG] = {"/cmd/setdebugflt", "/cmd/setdebugflt"};
inline constexpr const char *GET_DEBUG_FLT[MAX_LANG] = {"/cmd/getdebugflt", "/cmd/getdebugflt"};
inline constexpr const char *DATETIME[MAX_LANG] = {"/setvalue/setdatetime", "/setvalue/setdatetime"};
inline constexpr const char *OILCNT[MAX_LANG] = {"/setvalue/oilcounter", "/setvalue/oilcounter"};
}; // namespace MQTT_CMD

// ======================================================================================
// mqtt messages : texts that are used for mqtt messages from KM271
// ======================================================================================
namespace MQTT_MSG {
inline constexpr const char *DATETIME_QUEUED[MAX_LANG] = {"Datum und Uhrzeit zum Schreiben vorgemerkt", "date and time queued for writing"};
inline constexpr const char *ON[MAX_LANG] = {"An", "On"};
inline constexpr const char *OFF[MAX_LANG] = {"Aus", "Off"};
inline constexpr const char *MON[MAX_LANG] = {"Mo", "Mon"};
inline constexpr const char *TUE[MAX_LANG] = {"Di", "Tue"};
inline constexpr const char *WED[MAX_LANG] = {"Mi", "Wed"};
inline constexpr const char *THU[MAX_LANG] = {"Do", "Thu"};
inline constexpr const char *FRI[MAX_LANG] = {"Fr", "Fri"};
inline constexpr const char *SAT[MAX_LANG] = {"Sa", "Sat"};
inline constexpr const char *SUN[MAX_LANG] = {"So", "Sun"};
inline constexpr const char *DAYS[MAX_LANG] = {"Tage", "days"};
inline constexpr const char *HOURS[MAX_LANG] = {"Stunden", "hours"};
inline constexpr const char *SECONDS_PER_DAY[MAX_LANG] = {"s/Tag", "s/day"};
}; // namespace MQTT_MSG

// ======================================================================================
// topic decription for config values from KM271
// ======================================================================================
namespace KM_CFG_TOPIC {
inline constexpr const char *HC1_FROST_THRESHOLD[MAX_LANG] = {"HK1_Frost_ab", "hc1_frost_protection_threshold"};
inline constexpr const char *HC1_SUMMER_THRESHOLD[MAX_LANG] = {"HK1_Sommer_ab", "hc1_summer_mode_threshold"};
inline constexpr const char *HC2_FROST_THRESHOLD[MAX_LANG] = {"HK2_Frost_ab", "hc2_frost_protection_threshold"};
inline constexpr const char *HC2_SUMMER_THRESHOLD[MAX_LANG] = {"HK2_Sommer_ab", "hc2_summer_mode_threshold"};
inline constexpr const char *HC1_NIGHT_TEMP[MAX_LANG] = {"HK1_Nachttemperatur", "hc1_night_temp"};
inline constexpr const char *HC1_DAY_TEMP[MAX_LANG] = {"HK1_Tagtemperatur", "hc1_day_temp"};
inline constexpr const char *HC1_OPMODE[MAX_LANG] = {"HK1_Betriebsart", "hc1_operation_mode"};
inline constexpr const char *HC1_HOLIDAY_TEMP[MAX_LANG] = {"HK1_Urlaubtemperatur", "hc1_holiday_temp"};
inline constexpr const char *HC1_MAX_TEMP[MAX_LANG] = {"HK1_Max_Temperatur", "hc1_max_temp"};
inline constexpr const char *HC1_INTERPR[MAX_LANG] = {"HK1_Auslegung", "hc1_interpretation"};
inline constexpr const char *HC1_SWITCH_ON_TEMP[MAX_LANG] = {"HK1_Aufschalttemperatur", "hc1_switch_on_temperature"};
inline constexpr const char *HC1_SWITCH_OFF_THRESHOLD[MAX_LANG] = {"HK1_Aussenhalt_ab", "hc1_switch_off_threshold"};
inline constexpr const char *HC1_REDUCTION_MODE[MAX_LANG] = {"HK1_Absenkungsart", "hc1_reduction_mode"};
inline constexpr const char *HC1_HEATING_SYSTEM[MAX_LANG] = {"HK1_Heizsystem", "hc1_heating_system"};
inline constexpr const char *HC1_TEMP_OFFSET[MAX_LANG] = {"HK1_Temperatur_Offset", "hc1_temp_offset"};
inline constexpr const char *HC1_REMOTECTRL[MAX_LANG] = {"HK1_Fernbedienung", "hc1_remotecontrol"};
inline constexpr const char *HC2_NIGHT_TEMP[MAX_LANG] = {"HK2_Nachttemperatur", "hc2_night_temp"};
inline constexpr const char *HC2_DAY_TEMP[MAX_LANG] = {"HK2_Tagtemperatur", "hc2_day_temp"};
inline constexpr const char *HC2_OPMODE[MAX_LANG] = {"HK2_Betriebsart", "hc2_operation_mode"};
inline constexpr const char *HC2_HOLIDAY_TEMP[MAX_LANG] = {"HK2_Urlaubtemperatur", "hc2_holiday_temp"};
inline constexpr const char *HC2_MAX_TEMP[MAX_LANG] = {"HK2_Max_Temperatur", "hc2_max_temp"};
inline constexpr const char *HC2_INTERPR[MAX_LANG] = {"HK2_Auslegung", "hc2_interpretation"};
inline constexpr const char *WW_PRIO[MAX_LANG] = {"WW_Vorrang", "ww_priority"};
inline constexpr const char *HC2_SWITCH_ON_TEMP[MAX_LANG] = {"HK2_Aufschalttemperatur", "hc2_switch_on_temperature"};
inline constexpr const char *HC2_SWITCH_OFF_THRESHOLD[MAX_LANG] = {"HK2_Aussenhalt_ab", "hc2_switch_off_threshold"};
inline constexpr const char *HC2_REDUCTION_MODE[MAX_LANG] = {"HK2_Absenkungsart", "hc2_reduction_mode"};
inline constexpr const char *HC2_HEATING_SYSTEM[MAX_LANG] = {"HK2_Heizsystem", "hc2_heating_system"};
inline constexpr const char *HC2_TEMP_OFFSET[MAX_LANG] = {"HK2_Temperatur_Offset", "hc2_temp_offset"};
inline constexpr const char *HC2_REMOTECTRL[MAX_LANG] = {"HK2_Fernbedienung", "hc2_remotecontrol"};
inline constexpr const char *BUILDING_TYP[MAX_LANG] = {"Gebaeudeart", "building_type"};
inline constexpr const char *WW_TEMP[MAX_LANG] = {"WW_Temperatur", "ww_temp"};
inline constexpr const char *WW_OPMODE[MAX_LANG] = {"WW_Betriebsart", "ww_operation_mode"};
inline constexpr const char *WW_PROCESSING[MAX_LANG] = {"WW_Aufbereitung", "ww_processing"};
inline constexpr const char *WW_CIRCULATION[MAX_LANG] = {"WW_Zirkulation", "ww_circulation"};
inline constexpr const char *LANGUAGE[MAX_LANG] = {"Sprache", "language"};
inline constexpr const char *SCREEN[MAX_LANG] = {"Anzeige", "display"};
inline constexpr const char *BURNER_TYP[MAX_LANG] = {"Brennerart", "burner_type"};
inline constexpr const char *MAX_BOILER_TEMP[MAX_LANG] = {"Max_Kesseltemperatur", "max_boiler_temperature"};
inline constexpr const char *PUMP_LOGIC[MAX_LANG] = {"Pumplogik", "pump_logic_temp"};
inline constexpr const char *EXHAUST_THRESHOLD[MAX_LANG] = {"Abgastemperaturschwelle", "exhaust_gas_temperature_threshold"};
inline constexpr const char *BURNER_MIN_MOD[MAX_LANG] = {"Brenner_Min_Modulation", "burner_min_modulation"};
inline constexpr const char *BURNER_MOD_TIME[MAX_LANG] = {"Brenner_Mod_Laufzeit", "burner_modulation_runtime"};
inline constexpr const char *HC1_PROGRAM[MAX_LANG] = {"HK1_Programm", "hc1_program"};
inline constexpr const char *HC1_HOLIDAY_DAYS[MAX_LANG] = {"HK1_Ferien_Tage", "hc1_holiday_days"};
inline constexpr const char *HC1_TIMER01[MAX_LANG] = {"HK1_Timer01", "hc1_timer01"};
inline constexpr const char *HC1_TIMER02[MAX_LANG] = {"HK1_Timer02", "hc1_timer02"};
inline constexpr const char *HC1_TIMER03[MAX_LANG] = {"HK1_Timer03", "hc1_timer03"};
inline constexpr const char *HC1_TIMER04[MAX_LANG] = {"HK1_Timer04", "hc1_timer04"};
inline constexpr const char *HC1_TIMER05[MAX_LANG] = {"HK1_Timer05", "hc1_timer05"};
inline constexpr const char *HC1_TIMER06[MAX_LANG] = {"HK1_Timer06", "hc1_timer06"};
inline constexpr const char *HC1_TIMER07[MAX_LANG] = {"HK1_Timer07", "hc1_timer07"};
inline constexpr const char *HC1_TIMER08[MAX_LANG] = {"HK1_Timer08", "hc1_timer08"};
inline constexpr const char *HC1_TIMER09[MAX_LANG] = {"HK1_Timer09", "hc1_timer09"};
inline constexpr const char *HC1_TIMER10[MAX_LANG] = {"HK1_Timer10", "hc1_timer10"};
inline constexpr const char *HC1_TIMER11[MAX_LANG] = {"HK1_Timer11", "hc1_timer11"};
inline constexpr const char *HC1_TIMER12[MAX_LANG] = {"HK1_Timer12", "hc1_timer12"};
inline constexpr const char *HC1_TIMER13[MAX_LANG] = {"HK1_Timer13", "hc1_timer13"};
inline constexpr const char *HC1_TIMER14[MAX_LANG] = {"HK1_Timer14", "hc1_timer14"};
inline constexpr const char *HC2_PROGRAM[MAX_LANG] = {"HK2_Programm", "hc2_program"};
inline constexpr const char *HC2_HOLIDAY_DAYS[MAX_LANG] = {"HK2_Ferien_Tage", "hc2_holiday_days"};
inline constexpr const char *HC2_TIMER01[MAX_LANG] = {"HK2_Timer01", "hc2_timer01"};
inline constexpr const char *HC2_TIMER02[MAX_LANG] = {"HK2_Timer02", "hc2_timer02"};
inline constexpr const char *HC2_TIMER03[MAX_LANG] = {"HK2_Timer03", "hc2_timer03"};
inline constexpr const char *HC2_TIMER04[MAX_LANG] = {"HK2_Timer04", "hc2_timer04"};
inline constexpr const char *HC2_TIMER05[MAX_LANG] = {"HK2_Timer05", "hc2_timer05"};
inline constexpr const char *HC2_TIMER06[MAX_LANG] = {"HK2_Timer06", "hc2_timer06"};
inline constexpr const char *HC2_TIMER07[MAX_LANG] = {"HK2_Timer07", "hc2_timer07"};
inline constexpr const char *HC2_TIMER08[MAX_LANG] = {"HK2_Timer08", "hc2_timer08"};
inline constexpr const char *HC2_TIMER09[MAX_LANG] = {"HK2_Timer09", "hc2_timer09"};
inline constexpr const char *HC2_TIMER10[MAX_LANG] = {"HK2_Timer10", "hc2_timer10"};
inline constexpr const char *HC2_TIMER11[MAX_LANG] = {"HK2_Timer11", "hc2_timer11"};
inline constexpr const char *HC2_TIMER12[MAX_LANG] = {"HK2_Timer12", "hc2_timer12"};
inline constexpr const char *HC2_TIMER13[MAX_LANG] = {"HK2_Timer13", "hc2_timer13"};
inline constexpr const char *HC2_TIMER14[MAX_LANG] = {"HK2_Timer14", "hc2_timer14"};
inline constexpr const char *TIME_OFFSET[MAX_LANG] = {"Uhrzeit_Offset", "time_offset"};
inline constexpr const char *SOLAR_OPMODE[MAX_LANG] = {"Solar_Betriebsart", "solar_operation_mode"};
inline constexpr const char *SOLAR_ENABLE[MAX_LANG] = {"Solar_Aktivierung", "solar_enabled"};
inline constexpr const char *SOLAR_TEMP_MAX[MAX_LANG] = {"Solar_Maximaltemperatur", "solar_temp_max"};
inline constexpr const char *SOLAR_TEMP_MIN[MAX_LANG] = {"Solar_Minimaltemperatur", "solar_temp_min"};

}; // namespace KM_CFG_TOPIC

// constexpr const char=============================================================================
// constexpr const charription for status values from KM271
// constexpr const char=============================================================================
namespace KM_STAT_TOPIC {
inline constexpr const char *HC1_OV1_OFFTIME_OPT[MAX_LANG] = {"HK1_BW1_Ausschaltoptimierung", "hc1_ov1_off_time_optimization"};
inline constexpr const char *HC1_OV1_ONTIME_OPT[MAX_LANG] = {"HK1_BW1_Einschaltoptimierung", "hc1_ov1_on_time_optimization"};
inline constexpr const char *HC1_OV1_AUTOMATIC[MAX_LANG] = {"HK1_BW1_Automatik", "hc1_ov1_automatic"};
inline constexpr const char *HC1_OV1_WW_PRIO[MAX_LANG] = {"HK1_BW1_Warmwasservorrang", "hc1_ov1_ww_priority"};
inline constexpr const char *HC1_OV1_SCREED_DRY[MAX_LANG] = {"HK1_BW1_Estrichtrocknung", "hc1_ov1_screed_drying"};
inline constexpr const char *HC1_OV1_HOLIDAY[MAX_LANG] = {"HK1_BW1_Ferien", "hc1_ov1_holiday"};
inline constexpr const char *HC1_OV1_FROST[MAX_LANG] = {"HK1_BW1_Frostschutz", "hc1_ov1_frost_protection"};
inline constexpr const char *HC1_OV1_MANUAL[MAX_LANG] = {"HK1_BW1_Manuell", "hc1_ov1_manual"};

inline constexpr const char *HC1_OV2_SUMMER[MAX_LANG] = {"HK1_BW2_Sommer", "hc1_ov2_summer"};
inline constexpr const char *HC1_OV2_DAY[MAX_LANG] = {"HK1_BW2_Tag", "hc1_ov2_day"};
inline constexpr const char *HC1_OV2_NO_COM_REMOTE[MAX_LANG] = {"HK1_BW2_Keine_Komm_mit_FB", "hc1_ov2_no_conn_to_remotectrl"};
inline constexpr const char *HC1_OV2_REMOTE_ERR[MAX_LANG] = {"HK1_BW2_FB_fehlerhaft", "hc1_ov2_remotectrl_error"};
inline constexpr const char *HC1_OV2_FLOW_SENS_ERR[MAX_LANG] = {"HK1_BW2_Fehler_Vorlauffuehler", "hc1_ov2_failure_flow_sensor"};
inline constexpr const char *HC1_OV2_FLOW_AT_MAX[MAX_LANG] = {"HK1_BW2_Maximaler_Vorlauf", "hc1_ov2_flow_at_maximum"};
inline constexpr const char *HC1_OV2_EXT_SENS_ERR[MAX_LANG] = {"HK1_BW2_Externer_Stoereingang", "hc1_ov2_external_signal_input"};

inline constexpr const char *HC1_FLOW_SETPOINT[MAX_LANG] = {"HK1_Vorlaufsolltemperatur", "hc1_flow_setpoint"};
inline constexpr const char *HC1_FLOW_TEMP[MAX_LANG] = {"HK1_Vorlaufisttemperatur", "hc1_flow_temp"};
inline constexpr const char *HC1_ROOM_SETPOINT[MAX_LANG] = {"HK1_Raumsolltemperatur", "hc1_room_setpoint"};
inline constexpr const char *HC1_ROOM_TEMP[MAX_LANG] = {"HK1_Raumisttemperatur", "hc1_room_temp"};
inline constexpr const char *HC1_ON_TIME_OPT[MAX_LANG] = {"HK1_Einschaltoptimierung", "hc1_on_time_opt_duration"};
inline constexpr const char *HC1_OFF_TIME_OPT[MAX_LANG] = {"HK1_Ausschaltoptimierung", "hc1_off_time_opt_duration"};
inline constexpr const char *HC1_PUMP[MAX_LANG] = {"HK1_Pumpe", "hc1_pump"};
inline constexpr const char *HC1_MIXER[MAX_LANG] = {"HK1_Mischerstellung", "hc1_mixer"};
inline constexpr const char *HC1_HEAT_CURVE1[MAX_LANG] = {"HK1_Heizkennlinie_10_Grad", "hc1_heat_curve_10C"};
inline constexpr const char *HC1_HEAT_CURVE2[MAX_LANG] = {"HK1_Heizkennlinie_0_Grad", "hc1_heat_curve_0C"};
inline constexpr const char *HC1_HEAT_CURVE3[MAX_LANG] = {"HK1_Heizkennlinie_-10_Grad", "hc1_heat_curve_-10C"};

inline constexpr const char *HC2_OV1_OFFTIME_OPT[MAX_LANG] = {"HK2_BW1_Ausschaltoptimierung", "hc2_ov1_off_time_opt"};
inline constexpr const char *HC2_OV1_ONTIME_OPT[MAX_LANG] = {"HK2_BW1_Einschaltoptimierung", "hc2_ov1_on_time_opt"};
inline constexpr const char *HC2_OV1_AUTOMATIC[MAX_LANG] = {"HK2_BW1_Automatik", "hc2_ov1_automatic"};
inline constexpr const char *HC2_OV1_WW_PRIO[MAX_LANG] = {"HK2_BW1_Warmwasservorrang", "hc2_ov1_ww_priority"};
inline constexpr const char *HC2_OV1_SCREED_DRY[MAX_LANG] = {"HK2_BW1_Estrichtrocknung", "hc2_ov1_screed_drying"};
inline constexpr const char *HC2_OV1_HOLIDAY[MAX_LANG] = {"HK2_BW1_Ferien", "hc2_ov1_holiday"};
inline constexpr const char *HC2_OV1_FROST[MAX_LANG] = {"HK2_BW1_Frostschutz", "hc2_ov1_frost_protection"};
inline constexpr const char *HC2_OV1_MANUAL[MAX_LANG] = {"HK2_BW1_Manuell", "hc2_ov1_manual"};

inline constexpr const char *HC2_OV2_SUMMER[MAX_LANG] = {"HK2_BW2_Sommer", "hc2_ov2_summer"};
inline constexpr const char *HC2_OV2_DAY[MAX_LANG] = {"HK2_BW2_Tag", "hc2_ov2_day"};
inline constexpr const char *HC2_OV2_NO_COM_REMOTE[MAX_LANG] = {"HK2_BW2_Keine_Komm_mit_FB", "hc2_ov2_no_conn_to_remotectrl"};
inline constexpr const char *HC2_OV2_REMOTE_ERR[MAX_LANG] = {"HK2_BW2_FB_fehlerhaft", "hc2_ov2_remotectrl_error"};
inline constexpr const char *HC2_OV2_FLOW_SENS_ERR[MAX_LANG] = {"HK2_BW2_Fehler_Vorlauffuehler", "hc2_ov2_failure_flow_sensor"};
inline constexpr const char *HC2_OV2_FLOW_AT_MAX[MAX_LANG] = {"HK2_BW2_Maximaler_Vorlauf", "hc2_ov2_flow_at_maximum"};
inline constexpr const char *HC2_OV2_EXT_SENS_ERR[MAX_LANG] = {"HK2_BW2_Externer_Stoereingang", "hc2_ov2_external_signal_input"};

inline constexpr const char *HC2_FLOW_SETPOINT[MAX_LANG] = {"HK2_Vorlaufsolltemperatur", "hc2_flow_setpoint"};
inline constexpr const char *HC2_FLOW_TEMP[MAX_LANG] = {"HK2_Vorlaufisttemperatur", "hc2_flow_temp"};
inline constexpr const char *HC2_ROOM_SETPOINT[MAX_LANG] = {"HK2_Raumsolltemperatur", "hc2_room_setpoint"};
inline constexpr const char *HC2_ROOM_TEMP[MAX_LANG] = {"HK2_Raumisttemperatur", "hc2_room_temp"};
inline constexpr const char *HC2_ON_TIME_OPT[MAX_LANG] = {"HK2_Einschaltoptimierung", "hc2_on_time_opt_duration"};
inline constexpr const char *HC2_OFF_TIME_OPT[MAX_LANG] = {"HK2_Ausschaltoptimierung", "hc2_off_time_opt_duration"};
inline constexpr const char *HC2_PUMP[MAX_LANG] = {"HK2_Pumpe", "hc2_pump"};
inline constexpr const char *HC2_MIXER[MAX_LANG] = {"HK2_Mischerstellung", "hc2_mixer"};
inline constexpr const char *HC2_HEAT_CURVE1[MAX_LANG] = {"HK2_Heizkennlinie_10_Grad", "hc2_heat_curve_10C"};
inline constexpr const char *HC2_HEAT_CURVE2[MAX_LANG] = {"HK2_Heizkennlinie_0_Grad", "hc2_heat_curve_0C"};
inline constexpr const char *HC2_HEAT_CURVE3[MAX_LANG] = {"HK2_Heizkennlinie_-10_Grad", "hc2_heat_curve_-10C"};

inline constexpr const char *WW_OV1_AUTO[MAX_LANG] = {"WW_BW1_Automatik", "ww_ov1_auto"};
inline constexpr const char *WW_OV1_DESINFECT[MAX_LANG] = {"WW_BW1_Desinfektion", "ww_ov1_disinfection"};
inline constexpr const char *WW_OV1_RELOAD[MAX_LANG] = {"WW_BW1_Nachladung", "ww_ov1_reload"};
inline constexpr const char *WW_OV1_HOLIDAY[MAX_LANG] = {"WW_BW1_Ferien", "ww_ov1_holiday"};
inline constexpr const char *WW_OV1_ERR_DESINFECT[MAX_LANG] = {"WW_BW1_Fehler_Desinfektion", "ww_ov1_err_disinfection"};
inline constexpr const char *WW_OV1_ERR_SENSOR[MAX_LANG] = {"WW_BW1_Fehler_Fuehler", "ww_ov1_err_sensor"};
inline constexpr const char *WW_OV1_WW_STAY_COLD[MAX_LANG] = {"WW_BW1_Fehler_WW_bleibt_kalt", "ww_ov1_ww_stays_cold"};
inline constexpr const char *WW_OV1_ERR_ANODE[MAX_LANG] = {"WW_BW1_Fehler_Anode", "ww_ov1_err_anode"};

inline constexpr const char *WW_OV2_LOAD[MAX_LANG] = {"WW_BW2_Laden", "ww_ov2_load"};
inline constexpr const char *WW_OV2_MANUAL[MAX_LANG] = {"WW_BW2_Manuell", "ww_ov2_manual"};
inline constexpr const char *WW_OV2_RELOAD[MAX_LANG] = {"WW_BW2_Nachladen", "ww_ov2_reload"};
inline constexpr const char *WW_OV2_OFF_TIME_OPT[MAX_LANG] = {"WW_BW2_Ausschaltoptimierung", "ww_ov2_off_time_opt_duration"};
inline constexpr const char *WW_OV2_ON_TIME_OPT[MAX_LANG] = {"WW_BW2_Einschaltoptimierung", "ww_ov2_on_time_opt_duration"};
inline constexpr const char *WW_OV2_DAY[MAX_LANG] = {"WW_BW2_Tag", "ww_ov2_day"};
inline constexpr const char *WW_OV2_HOT[MAX_LANG] = {"WW_BW2_Warm", "ww_ov2_hot"};
inline constexpr const char *WW_OV2_PRIO[MAX_LANG] = {"WW_BW2_Vorrang", "ww_ov2_priority"};

inline constexpr const char *WW_SETPOINT[MAX_LANG] = {"WW_Solltemperatur", "ww_setpoint"};
inline constexpr const char *WW_TEMP[MAX_LANG] = {"WW_Isttemperatur", "ww_temp"};
inline constexpr const char *WW_ONTIME_OPT[MAX_LANG] = {"WW_Einschaltoptimierung", "ww_on_time_opt_duration"};
inline constexpr const char *WW_PUMP_CHARGE[MAX_LANG] = {"WW_Pumpentyp_Ladepumpe", "ww_pump_type_charge"};
inline constexpr const char *WW_PUMP_CIRC[MAX_LANG] = {"WW_Pumpentyp_Zirkulationspumpe", "ww_pump_type_circulation"};
inline constexpr const char *WW_PUMP_SOLAR[MAX_LANG] = {"WW_Pumpentyp_Absenkung_Solar", "ww_pump_type_groundwater_solar"};

inline constexpr const char *BOILER_SETPOINT[MAX_LANG] = {"Kessel_Vorlaufsolltemperatur", "boiler_setpoint"};
inline constexpr const char *BOILER_TEMP[MAX_LANG] = {"Kessel_Vorlaufisttemperatur", "boiler_temp"};
inline constexpr const char *BOILER_ON_TEMP[MAX_LANG] = {"Brenner_Einschalttemperatur", "boiler_switch_on_temp"};
inline constexpr const char *BOILER_OFF_TEMP[MAX_LANG] = {"Brenner_Ausschalttemperatur", "boiler_switch_off_temp"};

inline constexpr const char *BOILER_ERR_BURNER[MAX_LANG] = {"Kessel_Fehler_Brennerstoerung", "boiler_failure_burner"};
inline constexpr const char *BOILER_ERR_SENSOR[MAX_LANG] = {"Kessel_Fehler_Kesselfuehler", "boiler_failure_boiler_sensor"};
inline constexpr const char *BOILER_ERR_AUX_SENS[MAX_LANG] = {"Kessel_Fehler_Zusatzfuehler", "boiler_failure_aux_sensor"};
inline constexpr const char *BOILER_ERR_STAY_COLD[MAX_LANG] = {"Kessel_Fehler_Kessel_bleibt_kalt", "boiler_failure_boiler_stays_cold"};
inline constexpr const char *BOILER_ERR_GAS_SENS[MAX_LANG] = {"Kessel_Fehler_Abgasfuehler", "boiler_failure_exhaust_gas_sensor"};
inline constexpr const char *BOILER_ERR_EXHAUST[MAX_LANG] = {"Kessel_Fehler_Abgas_max_Grenzwert", "boiler_failure_exhaust_gas_over_limit"};
inline constexpr const char *BOILER_ERR_SAFETY[MAX_LANG] = {"Kessel_Fehler_Sicherungskette", "boiler_failure_safety_chain"};
inline constexpr const char *BOILER_ERR_EXT[MAX_LANG] = {"Kessel_Fehler_Externe_Stoerung", "boiler_failure_external"};

inline constexpr const char *BOILER_STATE_GASTEST[MAX_LANG] = {"Kessel_Betrieb_Abgastest", "boiler_state_exhaust_gas_test"};
inline constexpr const char *BOILER_STATE_STAGE1[MAX_LANG] = {"Kessel_Betrieb_Betrieb_Stufe1", "boiler_state_stage1"};
inline constexpr const char *BOILER_STATE_PROTECT[MAX_LANG] = {"Kessel_Betrieb_Kesselschutz", "boiler_state_boiler_protection"};
inline constexpr const char *BOILER_STATE_ACTIVE[MAX_LANG] = {"Kessel_Betrieb_Unter_Betrieb", "boiler_state_active"};
inline constexpr const char *BOILER_STATE_PER_FREE[MAX_LANG] = {"Kessel_Betrieb_Leistung_frei", "boiler_state_performance_free"};
inline constexpr const char *BOILER_STATE_PER_HIGH[MAX_LANG] = {"Kessel_Betrieb_Leistung_hoch", "boiler_state_performance_high"};
inline constexpr const char *BOILER_STATE_STAGE2[MAX_LANG] = {"Kessel_Betrieb_BetriebStufe2", "boiler_state_stage2"};

inline constexpr const char *BOILER_CONTROL[MAX_LANG] = {"Brenner_Ansteuerung", "burner_control"};
inline constexpr const char *EXHAUST_TEMP[MAX_LANG] = {"Abgastemperatur", "exhaust_gas_temp"};
inline constexpr const char *BOILER_LIFETIME_1[MAX_LANG] = {"Brenner_Laufzeit_Minuten65536", "burner_runtime_minutes65536"};
inline constexpr const char *BOILER_LIFETIME_2[MAX_LANG] = {"Brenner_Laufzeit_Minuten256", "burner_runtime_minutes256"};
inline constexpr const char *BOILER_LIFETIME_3[MAX_LANG] = {"Brenner_Laufzeit_Minuten", "burner_runtime_minutes"};
inline constexpr const char *BOILER_LIFETIME_4[MAX_LANG] = {"Brenner_Laufzeit_Summe", "burner_runtime_overall"};
inline constexpr const char *BOILER_CONSUMPTION[MAX_LANG] = {"Oelverbrauch_Gesamt_berechnet", "oil_consumption_overall_calc"};

inline constexpr const char *OUTSIDE_TEMP[MAX_LANG] = {"Aussentemperatur", "outside_temp"};
inline constexpr const char *OUTSIDE_TEMP_DAMPED[MAX_LANG] = {"Aussentemperatur_gedaempft", "outside_temp_damped"};

inline constexpr const char *VERSION_VK[MAX_LANG] = {"Versionsnummer_VK", "version_vk"};
inline constexpr const char *VERSION_NK[MAX_LANG] = {"Versionsnummer_NK", "version_nk"};
inline constexpr const char *MODULE_ID[MAX_LANG] = {"Modulkennung", "module_id"};

inline constexpr const char *ALARM_EXHAUST[MAX_LANG] = {"ERR_Alarmstatus_Abgasfuehler", "err_alarm_exhaust"};
inline constexpr const char *ALARM_02[MAX_LANG] = {"ERR_Alarmstatus_02", "err_alarm_02"};
inline constexpr const char *ALARM_BOILER_FLOW[MAX_LANG] = {"ERR_Alarmstatus_Kesselvorlauffuehler", "err_alarm_boiler_flow_sensor"};
inline constexpr const char *ALARM_08[MAX_LANG] = {"ERR_Alarmstatus_08", "err_alarm_08"};
inline constexpr const char *ALARM_BURNER[MAX_LANG] = {"ERR_Alarmstatus_Brenner", "err_alarm_burner"};
inline constexpr const char *ALARM_20[MAX_LANG] = {"ERR_Alarmstatus_20", "err_alarm_20"};
inline constexpr const char *ALARM_HC2_FLOW_SENS[MAX_LANG] = {"ERR_Alarmstatus_HK2-Vorlauffuehler", "err_alarm_HK2-flow_sensor"};
inline constexpr const char *ALARM_80[MAX_LANG] = {"ERR_Alarmstatus_80", "err_alarm_80"};

inline constexpr const char *SOLAR_LOAD[MAX_LANG] = {"Solar_Ladung", "solar_load"};
inline constexpr const char *SOLAR_WW[MAX_LANG] = {"Solar_Warmwasser", "solar_ww"};
inline constexpr const char *SOLAR_COLLECTOR[MAX_LANG] = {"Solar_Kollektor", "solar_collector"};
inline constexpr const char *SOLAR_RUNTIME[MAX_LANG] = {"Solar_Laufzeit", "solar_runtime"};
inline constexpr const char *SOLAR_9147[MAX_LANG] = {"Solar_9147", "solar_9147"};

}; // namespace KM_STAT_TOPIC

// ======================================================================================
// topic decription for error messages buffer from KM271
// ======================================================================================
namespace KM_ERR_TOPIC {
inline constexpr const char *ERR_BUFF_1[MAX_LANG] = {"Fehlerspeicher1", "error_buffer1"};
inline constexpr const char *ERR_BUFF_2[MAX_LANG] = {"Fehlerspeicher2", "error_buffer2"};
inline constexpr const char *ERR_BUFF_3[MAX_LANG] = {"Fehlerspeicher3", "error_buffer3"};
inline constexpr const char *ERR_BUFF_4[MAX_LANG] = {"Fehlerspeicher4", "error_buffer4"};
}; // namespace KM_ERR_TOPIC

// ======================================================================================
// decription for encode different config value arrays
// 1. GERMAN
// 2. ENGLISH
// ======================================================================================
namespace KM_CFG_ARRAY {
inline constexpr const char *OPMODE[MAX_LANG][3] = {{"Nacht", "Tag", "Automatik"}, {"night", "day", "auto"}};
inline constexpr const char *SCREEN[MAX_LANG][4] = {{"Automatik", "Kessel", "Warmwasser", "Aussen"}, {"auto", "boiler", "DHW", "outdoor"}};
inline constexpr const char *LANGUAGE[MAX_LANG][6] = {{"DE", "FR", "IT", "NL", "EN", "PL"}, {"DE", "FR", "IT", "NL", "EN", "PL"}};
inline constexpr const char *REDUCT_MODE[MAX_LANG][4] = {{"Abschalt", "Reduziert", "Raumhalt", "Aussenhalt"}, {"off", "fixed", "room", "outdoors"}};
inline constexpr const char *SUMMER[MAX_LANG][23] = {
    {"Sommer", "10 °C", "11 °C", "12 °C", "13 °C", "14 °C", "15 °C", "16 °C", "17 °C", "18 °C", "19 °C", "20 °C",
     "21 °C",  "22 °C", "23 °C", "24 °C", "25 °C", "26 °C", "27 °C", "28 °C", "29 °C", "30 °C", "Winter"},
    {"summer", "10 °C", "11 °C", "12 °C", "13 °C", "14 °C", "15 °C", "16 °C", "17 °C", "18 °C", "19 °C", "20 °C",
     "21 °C",  "22 °C", "23 °C", "24 °C", "25 °C", "26 °C", "27 °C", "28 °C", "29 °C", "30 °C", "winter"}};
inline constexpr const char *SWITCH_ON_TEMP[MAX_LANG][11] = {
    {"Aus", "1 °C", "2 °C", "3 °C", "4 °C", "5 °C", "6 °C", "7 °C", "8 °C", "9 °C", "10 °C"},
    {"off", "1 °C", "2 °C", "3 °C", "4 °C", "5 °C", "6 °C", "7 °C", "8 °C", "9 °C", "10 °C"},
};
inline constexpr const char *HEATING_SYSTEM[MAX_LANG][4] = {{"Aus", "Heizkoerper", "-", "Fussboden"}, {"off", "radiator", "-", "underfloor"}};
inline constexpr const char *ON_OFF[2][2] = {{"Aus", "An"}, {"off", "on"}};
inline constexpr const char *BUILDING_TYPE[MAX_LANG][3] = {{"Leicht", "Mittel", "Schwer"}, {"light", "medium", "heavy"}};
inline constexpr const char *CIRC_INTERVAL[MAX_LANG][8] = {{"Aus", "1", "2", "3", "4", "5", "6", "An"}, {"off", "1", "2", "3", "4", "5", "6", "on"}};
inline constexpr const char *BURNER_TYPE[MAX_LANG][3] = {{"1-stufig", "2-stufig", "Modulierend"}, {"1-stage", "2-stage", "modulated"}};
inline constexpr const char *EXHAUST_GAS_THRESHOLD[MAX_LANG][42] = {
    {"Aus", "50",  "55",  "60",  "65",  "70",  "75",  "80",  "85",  "90",  "95",  "100", "105", "110",
     "115", "120", "125", "130", "135", "140", "145", "150", "155", "160", "165", "170", "175", "180",
     "185", "190", "195", "200", "205", "210", "215", "220", "225", "230", "235", "240", "245", "250"},
    {"off", "50",  "55",  "60",  "65",  "70",  "75",  "80",  "85",  "90",  "95",  "100", "105", "110",
     "115", "120", "125", "130", "135", "140", "145", "150", "155", "160", "165", "170", "175", "180",
     "185", "190", "195", "200", "205", "210", "215", "220", "225", "230", "235", "240", "245", "250"}};
inline constexpr const char *HC_PROGRAM[MAX_LANG][9] = {{"Eigen", "Familie", "Frueh", "Spaet", "Vormittag", "Nachmittag", "Mittag", "Single", "Senior"},
                                                 {"custom", "family", "early", "late", "AM", "PM", "noon", "single", "senior"}};
inline constexpr const char *BURNER_STATE[MAX_LANG][5] = {{"Kessel AUS", "EIN (Stufe 1)", "-", "-", "EIN (Stufe 2)"},
                                                   {"Burner OFF", "ON (Stage 1)", "-", "-", "ON (Stage 2)"}};
inline constexpr const char *LOG_FILTER[MAX_LANG][6] = {
    {"Modus: Alarm", "Modus: Alarm + Info", "Modus: Logamatic Werte", "Modus: unbekannte Datagramme", "Modus: debug Datagramme", "Modus: SystemLog"},
    {"Mode: Alarm", "Mode: Alarm + Info", "Mode: Logamatic values", "Mode: unknown datagramms", "Mode: debug datagramms", "Mode: SystemLog"}};
}; // namespace KM_CFG_ARRAY

// ======================================================================================
// decription for encode error messages
// ======================================================================================
struct s_err_array {
  const char *idx[2][215] = {{// GERMAN
                             "Kein Fehler",
                             "Strategievorlauffuehler defekt",
                             "Aussenfuehler defekt",
                             "HK1-Vorlauffuehler defekt",
                             "HK2-Vorlauffuehler defekt",
                             "HK3-Vorlauffuehler defekt",
                             "HK4-Vorlauffuehler defekt",
                             "nicht belegt",
                             "Warmwasserfuehler defekt",
                             "Warmwasser bleibt kalt",
                             "Stoerung thermische Desinfektion",
                             "HK1-Fernbedienung defekt",
                             "HK2-Fernbedienung defekt",
                             "HK3-Fernbedienung defekt",
                             "HK4-Fernbedienung defekt",
                             "Keine Kommunikation mit HK1-Fernbedienung",
                             "Keine Kommunikation mit HK2-Fernbedienung",
                             "Keine Kommunikation mit HK3-Fernbedienung",
                             "Keine Kommunikation mit HK4-Fernbedienung",
                             "nicht belegt",
                             "Stoerung Brenner 1",
                             "Stoerung Brenner 2",
                             "Stoerung Brenner 3",
                             "Stoerung Brenner 4",
                             "Keine Verbindung mit Kessel 1",
                             "Keine Verbindung mit Kessel 2",
                             "Keine Verbindung mit Kessel 3",
                             "nicht belegt",
                             "nicht belegt",
                             "nicht belegt",
                             "Interner Fehler Nr. 1",
                             "Interner Fehler Nr. 2",
                             "Interner Fehler Nr. 3",
                             "Interner Fehler Nr. 4",
                             "HK5-Vorlauffuehler defekt",
                             "HK6-Vorlauffuehler defekt",
                             "HK7-Vorlauffuehler defekt",
                             "HK8-Vorlauffuehler defekt",
                             "nicht belegt",
                             "HK5-Fernbedienung defekt",
                             "HK6-Fernbedienung defekt",
                             "HK7-Fernbedienung defekt",
                             "HK8-Fernbedienung defekt",
                             "nicht belegt",
                             "Keine Kommunikation mit HK5-Fernbedienung",
                             "Keine Kommunikation mit HK6-Fernbedienung",
                             "Keine Kommunikation mit HK7-Fernbedienung",
                             "Keine Kommunikation mit HK8-Fernbedienung",
                             "nicht belegt",
                             "Kesselvorlauffuehler defekt",
                             "Kesselzusatzfuehler defekt",
                             "Kessel bleibt kalt",
                             "Stoerung Brenner",
                             "Stoerung Sicherheitskette",
                             "Externe Stoerung Kessel",
                             "Abgasfuehler defekt",
                             "Abgasgrenze ueberschritten",
                             "Externer Stoereingang (Pumpe) HK1",
                             "Externer Stoereingang (Pumpe) HK2",
                             "Externer Stoereingang (Pumpe) HK3",
                             "Externer Stoereingang (Pumpe) HK4",
                             "Externer Stoereingang (Pumpe) HK5",
                             "Externer Stoereingang (Pumpe) HK6",
                             "Externer Stoereingang (Pumpe) HK7",
                             "Externer Stoereingang (Pumpe) HK8",
                             "nicht belegt",
                             "Interner Fehler Nr. 5",
                             "Interner Fehler Nr. 6",
                             "Interner Fehler Nr. 7",
                             "Interner Fehler Nr. 8",
                             "Kein Master (Adr. 1) vorhanden",
                             "Adresskonflikt auf CAN-Bus",
                             "Adresskonflikt auf Steckplatz 1",
                             "Adresskonflikt auf Steckplatz 2",
                             "Adresskonflikt auf Steckplatz 3",
                             "Adresskonflikt auf Steckplatz 4",
                             "Adresskonflikt auf Steckplatz A",
                             "Falsches Modul auf Steckplatz 1",
                             "Falsches Modul auf Steckplatz 2",
                             "Falsches Modul auf Steckplatz 3",
                             "Falsches Modul auf Steckplatz 4",
                             "Falsches Modul auf Steckplatz A",
                             "Unbekanntes Modul auf Steckplatz 1",
                             "Unbekanntes Modul auf Steckplatz 2",
                             "Unbekanntes Modul auf Steckplatz 3",
                             "Unbekanntes Modul auf Steckplatz 4",
                             "Unbekanntes Modul auf Steckplatz A",
                             "Ruecklauffuehler defekt",
                             "Ext. Stoereingang (Inertanode) WW",
                             "Ext. Stoereingang (Pumpe) WW",
                             "Konfig. Ruecklauf bei Strategie",
                             "Konfig. Vorlauf bei Strategie",
                             "RESET",
                             "Handschalter Heizkreis 1",
                             "Handschalter Heizkreis 2",
                             "Handschalter Heizkreis 3",
                             "Handschalter Heizkreis 4",
                             "Handschalter Heizkreis 5",
                             "Handschalter Heizkreis 6",
                             "Handschalter Heizkreis 7",
                             "Handschalter Heizkreis 8",
                             "Handschalter Warmwasser",
                             "Handschalter Brenner",
                             "Handschalter Kesselkreis",
                             "Strategiemodul fehlt",
                             "Handschalter LAP Primaerpumpe",
                             "Handschalter LAP Sekundaerpumpe",
                             "Waermetauscherfuehler LAP defekt",
                             "Speicher unten Fuehler LAP defekt",
                             "Warmwasser Solarfuehler defekt",
                             "Kollektorfuehler defekt",
                             "Stoerung Brenner 5",
                             "Stoerung Brenner 6",
                             "Stoerung Brenner 7",
                             "Stoerung Brenner 8",
                             "Keine Verbindung mit Brennerautomat 1",
                             "Keine Verbindung mit Brennerautomat 2",
                             "Keine Verbindung mit Brennerautomat 3",
                             "Keine Verbindung mit Brennerautomat 4",
                             "Keine Verbindung mit Brennerautomat 5",
                             "Keine Verbindung mit Brennerautomat 6",
                             "Keine Verbindung mit Brennerautomat 7",
                             "Keine Verbindung mit Brennerautomat 8",
                             "Flaschenvorlauffuehler defekt",
                             "3-Wegeumschaltventil defekt",
                             "Fuellstand: Grenze unterschritten",
                             "Unterstation Waerme Unterversorgung",
                             "Unterstation Vorlauffuehler defekt",
                             "Kollektorfuehler defekt",
                             "Bypass-Ruecklauffuehler defekt",
                             "Bypass-Vorlauffuehler defekt",
                             "Waermemengenzaehler Vorlauf defekt",
                             "Waermemengenzaehler Ruecklauf defekt",
                             "Speicher 1 Fuehler unten defekt",
                             "Speicher 2 Fuehler unten defekt",
                             "Waermemengenzaehler Volumenstrommesser",
                             "Fehlerhafte Einstellung Solarmodul",
                             "Heizkreis 1 EIB-Fehler",
                             "Heizkreis 2 EIB-Fehler",
                             "Heizkreis 3 EIB-Fehler",
                             "Heizkreis 4 EIB-Fehler",
                             "Heizkreis 5 EIB-Fehler",
                             "Heizkreis 6 EIB-Fehler",
                             "Heizkreis 7 EIB-Fehler",
                             "Heizkreis 8 EIB-Fehler",
                             "Heizkreis 9 EIB-Fehler",
                             "Allgemeiner EIB-Fehler",
                             "Blockierender Fehler UBA",
                             "Verriegelnder Fehler UBA",
                             "Handbetrieb Solar Speicher 1",
                             "Handbetrieb Solar Speicher 2",
                             "Handbetrieb Heizkreis 0",
                             "Wartung erforderlich (Betriebsstunden)",
                             "Wartung erforderlich (Datum)",
                             "Warmwasser ist kalt",
                             "Handbetrieb Zubringerpumpe (PZB)",
                             "Handbetrieb EMS - Kessel 1",
                             "Handbetrieb EMS - Kessel 2",
                             "Handbetrieb EMS - Kessel 3",
                             "Handbetrieb EMS - Kessel 4",
                             "Handbetrieb EMS - Kessel 5",
                             "Handbetrieb EMS - Kessel 6",
                             "Handbetrieb EMS - Kessel 7",
                             "Handbetrieb EMS - Kessel 8",
                             "Stoerung EMS - Kessel 1",
                             "Stoerung EMS - Kessel 2",
                             "Stoerung EMS - Kessel 3",
                             "Stoerung EMS - Kessel 4",
                             "Stoerung EMS - Kessel 5",
                             "Stoerung EMS - Kessel 6",
                             "Stoerung EMS - Kessel 7",
                             "Stoerung EMS - Kessel 8",
                             "Stoerung EMS - Warmwasser",
                             "Wartung erforderlich EMS - Kessel 1",
                             "Wartung erforderlich EMS - Kessel 2",
                             "Wartung erforderlich EMS - Kessel 3",
                             "Wartung erforderlich EMS - Kessel 4",
                             "Wartung erforderlich EMS - Kessel 5",
                             "Wartung erforderlich EMS - Kessel 6",
                             "Wartung erforderlich EMS - Kessel 7",
                             "Wartung erforderlich EMS - Kessel 8",
                             "Alternativer WE Pumpe im Handbetrieb",
                             "Alternativer WE im Handbetrieb",
                             "Alternativer WE Ruecklauffuehler defekt",
                             "Alternativer WE Vorlauffuehler defekt",
                             "Alternativer WE Fuehler Puffer mitte",
                             "Alternativer WE Fuehler Puffer unten",
                             "Alternativer WE Fuehler Puffer oben",
                             "Alternativer WE Anlagen-Ruecklauffuehler",
                             "Alternativer WE Abgasfuehler defekt",
                             "Alternativer WE Kommunikation Brennerautomat",
                             "Alternativer WE Brennerautomat verriegelt",
                             "Alternativer WE Notkuehlung ausgeloest",
                             "FM458 Zuordnung Kessel 1",
                             "FM458 Zuordnung Kessel 2",
                             "FM458 Zuordnung Kessel 3",
                             "FM458 Zuordnung Kessel 4",
                             "FM458 Zuordnung Kessel 5",
                             "FM458 Zuordnung Kessel 6",
                             "FM458 Zuordnung Kessel 7",
                             "FM458 Zuordnung Kessel 8",
                             "FM458 Keine Verbindung zu Kessel 1",
                             "FM458 Keine Verbindung zu Kessel 2",
                             "FM458 Keine Verbindung zu Kessel 3",
                             "FM458 Keine Verbindung zu Kessel 4",
                             "FM458 Keine Verbindung zu Kessel 5",
                             "FM458 Keine Verbindung zu Kessel 6",
                             "FM458 Keine Verbindung zu Kessel 7",
                             "FM458 Keine Verbindung zu Kessel 8",
                             "FM458 Fuehler Vorlauf Strategie",
                             "FM458 Fuehler Ruecklauf Strategie",
                             "FM458 Konfiguration Ruecklauf Strategie",
                             "FM458 Konfiguration Vorlauf Strategie",
                             "FM458 Leistungsangabe fuer Kessel fehlt",
                             "unbekannter Fehler"},
                            {// ENGLISH
                             "no error",
                             "failure strategy flow sensor",
                             "failure outdoor sensor",
                             "failure hc1-flow sensor",
                             "failure hc2-flow sensor",
                             "failure hc3-flow sensor",
                             "failure hc4-flow sensor",
                             "not assigned",
                             "failure warm water sensor",
                             "Warm Water remains cold",
                             "Fault thermal disinfection",
                             "Fault hc1-remotecontrol",
                             "Fault hc2-remotecontrol",
                             "Fault hc3-remotecontrol",
                             "Fault hc4-remotecontrol",
                             "no communication to hc1-remote control",
                             "no communication to hc2-remote control",
                             "no communication to hc3-remote control",
                             "no communication to hc4-remote control",
                             "not assigned",
                             "Fault Burner 1",
                             "Fault Burner 2",
                             "Fault Burner 3",
                             "Fault Burner 4",
                             "no connection with boiler 1",
                             "no connection with boiler 2",
                             "no connection with boiler 3",
                             "not assigned",
                             "not assigned",
                             "not assigned",
                             "internal Error Nr. 1",
                             "internal Error Nr. 2",
                             "internal Error Nr. 3",
                             "internal Error Nr. 4",
                             "failure hc5-flow sensor",
                             "failure hc6-flow sensor",
                             "failure hc7-flow sensor",
                             "failure hc8-flow sensor",
                             "not assigned",
                             "Fault hc5-remotecontrol",
                             "Fault hc6-remotecontrol",
                             "Fault hc7-remotecontrol",
                             "Fault hc8-remotecontrol",
                             "not assigned",
                             "no communication to hc5-remote control",
                             "no communication to hc6-remote control",
                             "no communication to hc7-remote control",
                             "no communication to hc8-remote control",
                             "not assigned",
                             "failure Boiler flow sensor",
                             "failure Boiler auxiliary sensor",
                             "Boiler remains cold",
                             "Fault Burner",
                             "Fault safety chain",
                             "External fault boiler",
                             "failure Exhaust gas sensor",
                             "Exhaust limit exceeded",
                             "external fault input (pump) hc1",
                             "external fault input (pump) hc2",
                             "external fault input (pump) hc3",
                             "external fault input (pump) hc4",
                             "external fault input (pump) hc5",
                             "external fault input (pump) hc6",
                             "external fault input (pump) hc7",
                             "external fault input (pump) hc8",
                             "not assigned",
                             "internal Error Nr. 5",
                             "internal Error Nr. 6",
                             "internal Error Nr. 7",
                             "internal Error Nr. 8",
                             "no master (address 1) present",
                             "address conflict on CAN bus",
                             "address conflict on slot 1",
                             "address conflict on slot 2",
                             "address conflict on slot 3",
                             "address conflict on slot 4",
                             "address conflict on slot A",
                             "wrong module on slot 1",
                             "wrong module on slot 2",
                             "wrong module on slot 3",
                             "wrong module on slot 4",
                             "wrong module on slot A",
                             "unknown module on slot 1",
                             "unknown module on slot 2",
                             "unknown module on slot 3",
                             "unknown module on slot 4",
                             "unknown module on slot A",
                             "failure Return flow sensor",
                             "external fault input (anode) warm water",
                             "external fault input (pump) warm water",
                             "configuration return flow at strategy",
                             "configuration flow at strategy",
                             "RESET",
                             "manual switch heating circuit 1",
                             "manual switch heating circuit 2",
                             "manual switch heating circuit 3",
                             "manual switch heating circuit 4",
                             "manual switch heating circuit 5",
                             "manual switch heating circuit 6",
                             "manual switch heating circuit 7",
                             "manual switch heating circuit 8",
                             "manual switch warm water",
                             "manual switch burner",
                             "manual switch boiler circuit",
                             "strategy module missing",
                             "manual switch LAP primary pump",
                             "manual switch LAP secondary pump",
                             "failure LAP heat exchanger sensor",
                             "failure LAP storage bottom sensor",
                             "failure warm water solar sensor",
                             "failure collector sensor",
                             "Fault Burner 5",
                             "Fault Burner 6",
                             "Fault Burner 7",
                             "Fault Burner 8",
                             "no connection with burner control unit 1",
                             "no connection with burner control unit 2",
                             "no connection with burner control unit 3",
                             "no connection with burner control unit 4",
                             "no connection with burner control unit 5",
                             "no connection with burner control unit 6",
                             "no connection with burner control unit 7",
                             "no connection with burner control unit 8",
                             "failure cylinder flow sensor",
                             "failure 3-way diverter valve",
                             "fill level below limit",
                             "substation heat undersupply",
                             "failure substation flow sensor",
                             "failure collector sensor",
                             "failure bypass return sensor",
                             "failure bypass flow sensor",
                             "failure heat meter flow sensor",
                             "failure heat meter return sensor",
                             "failure storage 1 bottom sensor",
                             "failure storage 2 bottom sensor",
                             "heat meter flow rate sensor fault",
                             "incorrect solar module setting",
                             "heating circuit 1 EIB fault",
                             "heating circuit 2 EIB fault",
                             "heating circuit 3 EIB fault",
                             "heating circuit 4 EIB fault",
                             "heating circuit 5 EIB fault",
                             "heating circuit 6 EIB fault",
                             "heating circuit 7 EIB fault",
                             "heating circuit 8 EIB fault",
                             "heating circuit 9 EIB fault",
                             "general EIB fault",
                             "blocking fault UBA",
                             "locking fault UBA",
                             "manual operation solar storage 1",
                             "manual operation solar storage 2",
                             "manual operation heating circuit 0",
                             "maintenance required (operating hours)",
                             "maintenance required (date)",
                             "warm water is cold",
                             "manual operation feed pump (PZB)",
                             "manual operation EMS boiler 1",
                             "manual operation EMS boiler 2",
                             "manual operation EMS boiler 3",
                             "manual operation EMS boiler 4",
                             "manual operation EMS boiler 5",
                             "manual operation EMS boiler 6",
                             "manual operation EMS boiler 7",
                             "manual operation EMS boiler 8",
                             "Fault EMS boiler 1",
                             "Fault EMS boiler 2",
                             "Fault EMS boiler 3",
                             "Fault EMS boiler 4",
                             "Fault EMS boiler 5",
                             "Fault EMS boiler 6",
                             "Fault EMS boiler 7",
                             "Fault EMS boiler 8",
                             "Fault EMS warm water",
                             "maintenance required EMS boiler 1",
                             "maintenance required EMS boiler 2",
                             "maintenance required EMS boiler 3",
                             "maintenance required EMS boiler 4",
                             "maintenance required EMS boiler 5",
                             "maintenance required EMS boiler 6",
                             "maintenance required EMS boiler 7",
                             "maintenance required EMS boiler 8",
                             "alternative heat source pump in manual mode",
                             "alternative heat source in manual mode",
                             "failure alternative heat source return sensor",
                             "failure alternative heat source flow sensor",
                             "failure alternative heat source buffer sensor middle",
                             "failure alternative heat source buffer sensor bottom",
                             "failure alternative heat source buffer sensor top",
                             "failure alternative heat source system return sensor",
                             "failure alternative heat source exhaust sensor",
                             "alternative heat source burner control unit communication fault",
                             "alternative heat source burner control unit locked",
                             "alternative heat source emergency cooling triggered",
                             "FM458 assignment boiler 1",
                             "FM458 assignment boiler 2",
                             "FM458 assignment boiler 3",
                             "FM458 assignment boiler 4",
                             "FM458 assignment boiler 5",
                             "FM458 assignment boiler 6",
                             "FM458 assignment boiler 7",
                             "FM458 assignment boiler 8",
                             "FM458 no connection to boiler 1",
                             "FM458 no connection to boiler 2",
                             "FM458 no connection to boiler 3",
                             "FM458 no connection to boiler 4",
                             "FM458 no connection to boiler 5",
                             "FM458 no connection to boiler 6",
                             "FM458 no connection to boiler 7",
                             "FM458 no connection to boiler 8",
                             "FM458 flow sensor strategy",
                             "FM458 return sensor strategy",
                             "FM458 configuration return strategy",
                             "FM458 configuration flow strategy",
                             "FM458 boiler output rating missing",
                             "unknown error"}};
};

// ======================================================================================
// status messages from KM271
// ======================================================================================
namespace KM_INFO_MSG {
inline constexpr const char *CMD[MAX_LANG] = {"Befehl", "command"};
inline constexpr const char *RECV[MAX_LANG] = {"empfangen", "received"};
inline constexpr const char *INVALID[MAX_LANG] = {"ungültiger Parameter", "invalid parameter"};
inline constexpr const char *VALUE[MAX_LANG] = {"Wert", "value"};
inline constexpr const char *RESTARTED[MAX_LANG] = {"ESP hat neu gestartet!", "ESP has been restarted!"};
inline constexpr const char *HC1_SUMMER_MODE[MAX_LANG] = {"Heizung hat in Sommerbetrieb gewechselt ☀️", "Heating has changed to summer mode ☀️"};
inline constexpr const char *HC1_WINTER_MODE[MAX_LANG] = {"Heizung hat in Winterbetrieb gewechselt ❄️", "Heating has changed to winter mode ❄️"};
inline constexpr const char *HC2_SUMMER_MODE[MAX_LANG] = {"Heizkreis 2 hat in Sommerbetrieb gewechselt ☀️",
                                                   "Heating Circuit 2 has changed to summer mode ☀️"};
inline constexpr const char *HC2_WINTER_MODE[MAX_LANG] = {"Heizkreis 2 hat in Winterbetrieb gewechselt ❄️",
                                                   "Heating Circuit 2 has changed to winter mode ❄️"};
inline constexpr const char *HC1_FROST_MODE_ON[MAX_LANG] = {"Heizung hat in Frostmodus gewechselt ❄️", "Heating has changed to frost mode ❄️"};
inline constexpr const char *HC2_FROST_MODE_ON[MAX_LANG] = {"Heizkreis 2 hat in Frostmodus gewechselt ❄️",
                                                     "Heating Circuit 2 has changed to frost mode ❄️"};
inline constexpr const char *HC1_FROST_MODE_OFF[MAX_LANG] = {"Heizung hat den Frostmodus verlassen ❄️", "Heating has exited frost mode ❄️"};
inline constexpr const char *HC2_FROST_MODE_OFF[MAX_LANG] = {"Heizkreis 2 hat den Frostmodus verlassen ❄️",
                                                      "Heating Circuit 2 has exited frost mode ❄️"};
}; // namespace KM_INFO_MSG

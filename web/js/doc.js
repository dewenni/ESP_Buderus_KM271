// --------------------------------------
// --------------------------------------
document.addEventListener("DOMContentLoaded", function () {
  initCrashDiagnostics();
  // call user functions
  initPageHeader();
  initMobileNavigation();
  initDashboardStatusIcons();
  initControlSliders();
  initEquipmentPages();
  initInformationPages();
  initAlarms();
  initLogType();
  initDashboardCharts();
  initWeeklyPrograms();
  initMqttConnectionStatus();
  initHomeAssistantSettings();
  initWiFiApDialog();
  initWiFiSsidDialog();
  loadSimulatedData();

  const preset = document.getElementById("p12_gpio_preset");
  const applyPreset = document.getElementById("p12_gpio_apply");
  function updatePresetButton() {
    applyPreset.disabled = !preset.value || typeof ws === "undefined" || ws?.readyState !== WebSocket.OPEN;
  }
  preset.addEventListener("change", updatePresetButton);
  window.addEventListener("webui:connected", updatePresetButton);
  window.addEventListener("webui:disconnected", updatePresetButton);
  applyPreset.addEventListener("click", () => {
    updatePresetButton();
    if (!applyPreset.disabled) sendData("p12_boards", preset.value);
  });
  updatePresetButton();

  document.getElementById("p12_gpio_open").addEventListener("click", () => {
    const selector = document.querySelector("[data-settings-select]");
    selector.value = "device";
    selector.dispatchEvent(new Event("change"));
    const section = document.getElementById("p12_gpio_section");
    section.open = true;
    section.querySelector("summary").focus();
    section.scrollIntoView({ block: "start" });
  });

  // Both Ethernet help buttons open the same local, keyboard-accessible dialog.
  document
    .querySelectorAll("#p12_eth_open_dialog_btn, #p12_eth_lvl_shift_info")
    .forEach(button => button.addEventListener("click", function () {
      button.focus();
      document.getElementById("p12_eth_dialog").showModal();
    }));

  // ETH: close dialog to show w5500 configuration
  document
    .getElementById("p12_eth_close_dialog_btn")
    .addEventListener("click", function () {
      document.getElementById("p12_eth_dialog").close();
    });

  // GPIO: open dialog to show GPIO configuration
  document
    .getElementById("p12_gpio_open_dialog_btn")
    .addEventListener("click", function () {
      document.getElementById("p12_gpio_dialog").showModal();
    });

  // GPIO: close dialog to show GPIO configuration
  document
    .getElementById("p12_gpio_close_dialog_btn")
    .addEventListener("click", function () {
      document.getElementById("p12_gpio_dialog").close();
    });

  // Event-Listener for pushover test-message
  document
    .getElementById("p12_pushover_test_btn")
    .addEventListener("click", function () {
      var text = document.getElementById("p12_pushover_test_msg").value;
      sendData("p12_pushover_test_msg_cmd", text);
    });

  // Event-Listener for oilcounter set value
  document
    .getElementById("p02_oilmeter_btn")
    .addEventListener("click", function () {
      var text = document.getElementById("p02_oilmeter_set").value;
      sendData("p02_oilmeter_set_cmd", text);
    });

  // refresh log when tab10 is clicked
  document.querySelectorAll('a[data-tab="tab10"]').forEach(function (el) {
    el.addEventListener("click", function (e) {
      e.preventDefault();
      console.log("refresh log");
      sendData("refresh_log", "");
    });
  });
});

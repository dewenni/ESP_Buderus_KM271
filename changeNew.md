# v6.1.1

Bugfix release for v6.1.0: correct weekly heating program storage and keep all timer switching points visible in the logger.

## Fixes

- **Correct chronological storage of weekly heating periods for heating circuits 1 and 2.** Added periods were previously placed in the next free slots, potentially leaving a new Monday period behind the existing Sunday period. The timeline displayed the periods in time order even when their storage order differed. Saving now rebuilds the complete program as chronological ON/OFF pairs without gaps; only changed three-point blocks are transmitted. Week-crossing pairs and the special Sunday 24:00 encoding are preserved.
- **Complete timer logger entries:** shortened timer labels such as `hc1_T01` and removed redundant spaces so all three switching points fit within the existing log-line limit, including the timestamp. The same compact output is used by the Telnet stream. MQTT topics and payloads are unchanged.

## After updating

- **Repair existing programs:** open each affected heating circuit's Timer tab, open an existing heating period and save it again, even without changing its times. This reorders that circuit's complete custom program. Installing the firmware or restarting alone does not rewrite existing timer data.
- Check the resulting program and verify the next automatic switching event. The custom program is used with operating mode **Auto** and program **Custom / Eigen** selected.
- Multi-block writes are not atomic. After an interrupted or failed write, obtain fresh controller data and inspect the program before retrying.

This patch is based on v6.1.0 and does not include the new operating-history chart.

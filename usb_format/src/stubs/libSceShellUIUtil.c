/* Link-Attrappe für libSceShellUIUtil.sprx, die das SDK nicht mitbringt (wie im PS5 Cooling Center).
 *
 * Der Makefile baut sie nach build/stubs/; ausgeführt wird sie nie. Sie trägt die Bibliothek nur als NEEDED in
 * usb_format.elf ein, damit der Lader die echte /system_ex/common_ex/lib/libSceShellUIUtil.sprx beim Start lädt.
 * Gesucht werden die Funktionen zur Laufzeit per dynsym (platform_ps5.c, plat_close_browser). */

int sceShellUIUtilInitialize(void) { return 0; }

int sceShellUIUtilLaunchByUri(const char *uri, void *param) {
    (void)uri;
    (void)param;
    return 0;
}

#include <esp_idf_version.h>

/* Use the ESP-IDF 6.1 common CA bundle with the SDK's standard TLS verifier. */
#if ESP_IDF_VERSION_MAJOR == 6 && ESP_IDF_VERSION_MINOR == 1
    .section .rodata.github_ca_bundle,"a",@progbits
    .balign 4
    .global _binary_x509_crt_bundle_start, _binary_x509_crt_bundle_end
    .global x509_crt_bundle, x509_crt_bundle_length
    .type x509_crt_bundle, @object
x509_crt_bundle:
_binary_x509_crt_bundle_start:
    .incbin "include/github_ca_bundle.bin"
_binary_x509_crt_bundle_end:
    .size x509_crt_bundle, . - x509_crt_bundle
    .balign 4
    .type x509_crt_bundle_length, @object
x509_crt_bundle_length:
    .long _binary_x509_crt_bundle_end - _binary_x509_crt_bundle_start
    .size x509_crt_bundle_length, . - x509_crt_bundle_length
#endif

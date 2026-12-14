# Wrapper for ESPHome builds on this PC.
# Windows long-path limit (260 chars) breaks ESP-IDF's esp_hosted extraction:
# keep the project in C:\p4 and the IDF toolchain in C:\idf.
$env:ESPHOME_ESP_IDF_PREFIX = 'C:\idf'
esphome @args

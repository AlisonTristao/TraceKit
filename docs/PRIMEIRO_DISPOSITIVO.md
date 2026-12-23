# Meu primeiro dispositivo

Do zero a um sensor no TraceView: primeiro pelo cabo USB, depois por Wi-Fi cifrado. A leitura é
simulada, então basta a placa.

**Você precisa de:**

- uma placa ESP32-S3 com 16 MB de flash e porta USB nativa (para 4 ou 8 MB, veja o passo 1);
- o [PlatformIO](https://platformio.org/install), o Git e o
  [TraceView](https://github.com/AlisonTristao/TraceView);
- internet no primeiro build, que baixa o ESP-IDF e demora bem mais que os seguintes.

## 1. Criar o projeto

```text
mkdir meu_sensor
cd meu_sensor
git init
git submodule add https://github.com/AlisonTristao/TraceKit.git components/TraceKit
mkdir main data
```

A pasta tem de se chamar `TraceKit`: o ESP-IDF usa o nome dela.

Copie `components/TraceKit/partitions/tracekit_16mb.csv` para `partitions.csv`, na raiz do
projeto. Se a sua placa tem 4 ou 8 MB, copie a tabela desse tamanho e troque `16MB` nos dois
arquivos abaixo.

**`CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(meu_sensor)
```

**`main/CMakeLists.txt`**

```cmake
idf_component_register(SRCS "main.cpp" INCLUDE_DIRS "." REQUIRES TraceKit esp_timer)
```

**`platformio.ini`**

```ini
[platformio]
src_dir = main

[env:esp32-s3]
platform = espressif32
board = esp32-s3-devkitc-1
framework = espidf
monitor_speed = 115200
board_upload.flash_size = 16MB
board_build.partitions = partitions.csv
board_build.filesystem = littlefs
extra_scripts = post:components/TraceKit/tools/pio_recovery.py
```

**`sdkconfig.defaults`**

```ini
CONFIG_TINYUSB_CDC_ENABLED=y
CONFIG_TINYUSB_CDC_COUNT=1
CONFIG_ESP_CONSOLE_UART_DEFAULT=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y
```

**`.gitignore`** (a chave e a senha do Wi-Fi nunca vão para o repositório)

```text
.pio/
managed_components/
sdkconfig
sdkconfig.*
!sdkconfig.defaults
*.key
data/wifi.txt
```

## 2. Escrever a aplicação

**`main/main.cpp`**

```cpp
#include <TraceKit.h>

#include <cmath>

#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class MeuSensor : public tracekit::App {
public:
    // Quem é o dispositivo.
    tracekit::DeviceConfig config() const override {
        return {.name = "meu-sensor"};
    }

    // O que o TraceView pode plotar.
    void topics(tracekit::Topics& t) override {
        t.topic("clima", tracekit::Hz(2)).f32("temperatura", &temperatura_, "°C", 0.f, 50.f);
    }

    // O que o terminal pode chamar.
    void commands(tracekit::Commands& c) override {
        c.module("clima", "Sensor de temperatura")
            .add("agora", [this]() -> uint8_t {
                tracekit::printf("%.1f C\n", static_cast<double>(temperatura_));
                return RESULT_OK;
            }, "clima -agora");
    }

    // O laço da aplicação: troque a conta pela leitura do seu sensor.
    void run() {
        while (true) {
            const double segundos = esp_timer_get_time() / 1e6;
            temperatura_ = static_cast<float>(25.0 + 5.0 * std::sin(segundos / 5.0));
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

private:
    float temperatura_ = 25.f;
};

MeuSensor app;
TraceKit device(app);

extern "C" void app_main() {
    if (device.begin() != ESP_OK) return;  // o motivo já está no log
    app.run();
}
```

A aplicação só atualiza a variável. A biblioteca lê e publica, e só enquanto alguém assiste.

## 3. Gravar e ver no TraceView

```text
pio run -t upload
```

1. Conecte a porta USB nativa da placa ao PC.
2. No TraceView, adicione um dispositivo chamado `meu-sensor` (Serial, automático, sem chave).
3. Adicione um gráfico com o tópico `clima`, campo `temperatura`: uma onda entre 20 e 30 °C.
4. Abra o terminal e digite `clima -agora`.

Não apareceu? Os logs saem pela UART, a outra porta USB da placa: `pio device monitor`.

## 4. Passar para o Wi-Fi

Os links por rádio exigem uma chave, criada a partir de duas senhas que você escolhe. A **E**
protege a conversa com o TraceView; a **L** só é usada com o dongle ESP-NOW. O script
pergunta as duas:

```text
python components/TraceKit/tools/provision_key.py
```

1. Copie o `bally.key` gerado para a pasta `data/`.
2. Crie `data/wifi.txt` com a sua rede (2,4 GHz), uma por linha: `nome,senha`.
3. Troque o link no `config()`:

   ```cpp
   return {.name = "meu-sensor", .link = tracekit::Link::Tcp};
   ```

4. Grave os arquivos e o firmware:

   ```text
   pio run -t uploadfs
   pio run -t upload
   ```

5. No TraceView, mude o dispositivo para TCP (`meu-sensor.local`) e informe a senha E.

Daqui em diante o cabo é opcional: *File → Upload Firmware* atualiza pela rede.

## Próximos passos

- **Ajustar valores sem recompilar:** [configurações persistentes](../README.md#configurações-persistentes).
- **Agir no hardware:** [exemplo 03](../examples/03_relay_actuator).
- **Usar bateria:** [exemplo 07](../examples/07_sleep_sensor).
- **Todos os métodos:** [referência da API](API.md).

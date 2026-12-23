# Referência da API

Resumo do que a aplicação usa. Os detalhes de cada item estão nos comentários dos headers em
[`include/`](../include), que são a fonte oficial. Para começar do zero, veja
[Meu primeiro dispositivo](PRIMEIRO_DISPOSITIVO.md).

```cpp
#include <TraceKit.h>   // traz tudo abaixo
```

- [`tracekit::App`](#tracekitapp)
- [`TraceKit`](#tracekit)
- [Tópicos](#tópicos)
- [Comandos](#comandos)
- [Configurações persistentes](#configurações-persistentes)
- [Funções livres](#funções-livres)
- [Arquivos](#arquivos)
- [Comunicação entre dispositivos](#comunicação-entre-dispositivos)
- [`DeviceConfig`](#deviceconfig)
- [`StorageConfig`](#storageconfig)
- [Erros](#erros)
- [Em qual task cada função roda](#em-qual-task-cada-função-roda)

## `tracekit::App`

O dispositivo inteiro numa classe. Só `config()` é obrigatório. As funções são chamadas uma vez,
dentro do `begin()`, e o objeto deve viver tanto quanto o dispositivo (use uma global).

| Método | Finalidade |
|---|---|
| `DeviceConfig config() const` | Nome, link, memória, rede |
| `StorageConfig storage() const` | Sistema de arquivos e chave |
| `void settings(Settings&)` | Valores salvos no NVS. Carregados antes de `commands()` e `topics()` |
| `void commands(Commands&)` | O que o terminal pode chamar |
| `void topics(Topics&)` | O que o TraceView pode plotar |
| `TraceKit& device()` | O dispositivo, disponível a partir do `begin()` |

Alternativa sem classe: `TraceKit device(device_config, storage_config)` e
`device.begin(app_commands, app_topics)`, como no [exemplo 01](../examples/01_minimal).

## `TraceKit`

Salvo indicação, os métodos podem ser chamados de qualquer task. Nenhum pode ser chamado de uma
interrupção.

### Ciclo de vida

| Método | Descrição |
|---|---|
| `esp_err_t begin()` | Sobe tudo. Chame uma vez. `ESP_OK` ou o erro, também em `last_error()` e no log |
| `State state()` | `Stopped`, `Starting`, `Ready` (sem par), `Connected` ou `Failed` |
| `uint8_t degraded()` | Bits do que faltou: `kNoStorage`, `kNoKey`, `kLinkFallback` |
| `const ErrorInfo& last_error()` | Última falha: `code`, `module`, `message` |
| `void routine()` | Só com `Threading::Manual`: uma passada completa, a cada 1–10 ms, sempre da mesma task |
| `void tick()` | Só a manutenção. O `routine()` já a chama |

### Link e identidade

| Método | Descrição |
|---|---|
| `Link active_link()` | O link em uso neste boot |
| `bool connected()` | Há alguém conectado |
| `esp_err_t set_link(Link)` | Salva o link do próximo boot. Vale com `Link::FromSettings` |
| `uint32_t source_id()` | Identidade fixa, derivada do MAC |
| `uint32_t boot_id()` | Contador de boots |

### Telemetria

| Método | Descrição |
|---|---|
| `bool publish(topic)` | Publica agora, além da taxa periódica, se houver assinante |
| `bool subscribed(topic)` | Alguém assina o tópico |
| `bool write_stream(topic, samples, count, rate_hz, timestamp_us)` | Enfileira um bloco de um tópico `stream()`. Uma task por stream; nunca bloqueia |

`topic` é o nome ou, de preferência, o `tracekit::Topic` devolvido na declaração, que dispensa a
busca pelo nome.

### Terminal

| Método | Descrição |
|---|---|
| `bool run(const char* linha)` | Executa um comando como se fosse digitado. `false`: fila cheia ou linha longa demais |
| `TinyShell* shell()` | Avançado. `nullptr` antes do `begin()` |

### Configurações

| Método | Descrição |
|---|---|
| `bool set_setting(nome, valor)` | Valida, aplica, salva e chama o `on_change` |
| `bool save_setting(nome)` | Salva o valor que a aplicação já pôs na variável |
| `bool get_setting(nome, out, size)` | Valor atual em texto |

### Data e hora

| Método | Descrição |
|---|---|
| `bool time_valid()` | A hora foi acertada desde que a placa foi ligada |
| `time_t now()` / `int64_t now_us()` | UTC em segundos / microssegundos |
| `TimeSource time_source()` | `None`, `Sntp`, `Manual` ou `Application` |
| `bool set_time(time_t utc)` | Acerta a partir de outra fonte (GPS, chip RTC) |

### Energia e sono

| Método | Descrição |
|---|---|
| `void set_power_mode(PowerMode)` | `Performance` ou `Saving` |
| `PowerMode power_mode()` | Modo atual |
| `bool sleep_for(uint64_t ms)` | Sono profundo. Não retorna, a menos que o sono esteja bloqueado (`false`) |
| `bool sleep_until(time_t utc)` | Até um horário. Exige hora válida |
| `WakeReason wake_reason()` | `PowerOn`, `Timer`, `Gpio` ou `Other` |
| `uint32_t wake_count()` | Despertares desde que a placa foi ligada |
| `bool stay_awake()` | O sono está bloqueado (`btp -awake` ou `awake_gpio`) |

### Outros

| Método | Descrição |
|---|---|
| `FileSystem* fs()` | LittleFS ou cartão SD. `nullptr` se nada foi montado |
| `const DeviceConfig& device_config()` | A configuração em uso |
| `const StorageConfig& storage_config()` | Idem, do armazenamento |
| `btp::Node* node()` | Avançado: use só na task de comunicação |

## Tópicos

Header: [`tracekit/topics.h`](../include/tracekit/topics.h). Um tópico só é publicado enquanto
alguém o assina, até a taxa declarada.

| Declaração em `Topics` | Uso |
|---|---|
| `topic(nome, taxa)` | Campos numéricos e booleanos |
| `text(nome, taxa, fn)` | Texto livre (Text Board), até 1024 bytes |
| `stream(nome, max_amostras, unidade, blocos)` | Blocos `int16` contínuos (áudio, vibração), enviados com `write_stream()` |
| `bytes(nome, taxa, max_bytes, fn)` | Conteúdo binário que o receptor sabe decodificar. A função devolve 0 quando não há nada novo |

Taxas: `Hz(10)`, `Hz(0.2)` ou `OnEvent` (só com `publish()`).

| Encadeado em `topic()` | Descrição |
|---|---|
| `f32`, `i32`, `u32`, `i16`, `u16`, `i8`, `u8`, `boolean` | `(nome, &variável, …)` liga à variável; `(nome, …)` deixa para o `fill()` |
| `f64(nome, …)` | Só com `fill()`: 8 bytes não são lidos de uma vez no ESP32 |
| `range(min, max)` | Faixa esperada do último campo |
| `nullable()` | O último campo pode ficar sem valor (`put_null`) |
| `fill(fn)` | Preenche a amostra inteira, para campos que precisam ser coerentes entre si |
| `id(n)` | Fixa o ID. Padrão: ordem de declaração, a partir de `0x0101` |
| `version(n)` | Versão do formato. Aumente quando o conteúdo mudar |

No `fill()`, chame `put(nome, valor)` para cada campo, **na ordem da declaração**. Nome, ordem ou
tipo errado descarta a amostra.

A lista completa de tópicos precisa caber no preset de memória. Quando não cabe, o `begin()`
registra um erro no log e o TraceView não recebe os tópicos: use um preset maior.

## Comandos

Header: [`tracekit/commands.h`](../include/tracekit/commands.h).

```cpp
c.module("rele", "Relé da bomba").add("liga", liga, "rele -liga <0|1>");
```

- A função recebe até 8 argumentos (inteiros, `float`, `double`, `bool`, `const char*`,
  `std::string_view`) e devolve `uint8_t`: `RESULT_OK` (0) ou um código de erro.
- Os argumentos são separados por vírgula: `led -rgb 0, 30, 0`.
- Os comandos rodam um por vez, na task do shell. Um comando lento não para a telemetria.
- Os módulos `btp`, `cfg` e `help` são da biblioteca.

## Configurações persistentes

Header: [`tracekit/settings.h`](../include/tracekit/settings.h).

| Declaração em `Settings` | Tipo |
|---|---|
| `boolean`, `u8`, `u16`, `u32`, `i32`, `f32` | `(nome, &variável, padrão)` |
| `text` | `(nome, buffer, tamanho, padrão)`, até 64 caracteres |

Encadeados: `range(min, max)`, `unit("ms")`, `help("…")`, `reboot()` (só vale no próximo boot) e
`on_change(fn)`.

O nome tem de 1 a 15 caracteres, e cabem até 32 configurações. Um valor salvo que não serve mais
(tipo ou faixa mudou) volta ao padrão, com aviso no log.

## Funções livres

| Função | Descrição |
|---|---|
| `tracekit::printf(fmt, …)` | Dentro de um comando, é a saída dele. Fora, aparece nos terminais abertos |
| `tracekit::log(nível, fmt, …)` | Linha no painel de log: `Info`, `Warn`, `Error`, `Debug`, `Command`. Até 480 bytes. `false`: descartada |
| `tracekit::log_record(nível, t_us, texto, n)` | Envia depois uma linha guardada, com a hora original |
| `tracekit::progress(rótulo, %)` | Barra de progresso no terminal |
| `tracekit::in_command()` | A task atual está executando um comando |
| `tracekit::identity()` | `source_id`, `boot_id` e `peer_uuid`, mesmo antes do `begin()` |

## Arquivos

Header: [`tracekit/filesystem.h`](../include/tracekit/filesystem.h). Os nomes são relativos à raiz
do volume. `..` e caminhos absolutos são recusados.

| Método de `FileSystem` | Descrição |
|---|---|
| `read(nome, buffer, capacidade, &tamanho)` | Lê o arquivo inteiro. `false` se não couber |
| `write` / `append(nome, dados, tamanho)` | Substitui / acrescenta |
| `exists`, `size`, `remove`, `rename` | `size` devolve -1 se o arquivo não existe |
| `list(fn, contexto)` | Percorre os arquivos da raiz |
| `usage(&total, &usado)` | Espaço em bytes |

## Comunicação entre dispositivos

Header: [`tracekit/peer.h`](../include/tracekit/peer.h). Um segundo link, cifrado, sobre um
transporte da aplicação (rádio, LoRa, cabo). Implemente `PeerTransport` (`max_datagram()` e
`send()`) e preencha `DeviceConfig::peer`.

| Método de `TraceKit` | Descrição |
|---|---|
| `peer_send(canal, dados, n)` | Enfileira uma mensagem. Nunca bloqueia |
| `peer_receive(datagrama, n)` | O transporte entrega aqui o que recebeu |
| `max_peer_message()` | Maior mensagem: o datagrama menos 56 bytes |
| `peer_stats()` | Contadores de envio, recepção e descarte |
| `set_peer_password(senha)` / `has_peer_key()` | Senha do grupo, salva no NVS. Sem ela nada é enviado nem aceito |

## `DeviceConfig`

Header: [`tracekit/config.h`](../include/tracekit/config.h). Só `name` é obrigatório. Nos
inicializadores designados, os campos seguem **esta ordem**.

| Campo | Padrão | Descrição |
|---|---|---|
| `name` | — | 1 a 29 caracteres ASCII. Vale para BLE, mDNS, USB e TraceView |
| `link` | `Serial` | `Serial`, `Tcp`, `Ble`, `EspNow` ou `FromSettings` |
| `fallback` | `Serial` | Usado por `FromSettings` quando nada foi salvo |
| `memory` | `Medium` | `Small`, `Medium` ou `Large` |
| `threading` | `Auto` | `Manual`: a aplicação chama `routine()` |
| `comms` | núcleo 0, prioridade 10, 5 KB | Task de comunicação |
| `shell` | qualquer núcleo, 5 KB | Task dos comandos |
| `wifi` | arquivo `wifi.txt` | `ssid`, `password`, `file`, `buffers` |
| `tcp` | porta 44300 | |
| `espnow` | canal 1 | `peer_mac` (do dongle) e `channel` |
| `serial_port` | `Auto` | `Usb`, `Uart` ou `UsbJtag` |
| `usb` | a biblioteca instala | Para quem instala o próprio TinyUSB |
| `uart` | porta 0, 921600 baud | Pinos, baud e silêncio do console |
| `serial_cleartext` | `false` | Serial sem cifra, mesmo com chave |
| `source_info` | vazio | Até 8 linhas extras no cartão do dispositivo |
| `peer` | desligado | Comunicação entre dispositivos |
| `debug_log` | `false` | Passos do boot e memória no console |
| `time` | Brasília, SNTP a cada 6 h | `tz`, `sntp`, `server`, `sync_hours` |
| `power` | `Performance` | `mode`, `idle_ms` |
| `sleep` | sem GPIO, 300 ms | `wake_gpio`, `wake_level`, `awake_gpio`, `awake_level`, `flush_ms` |
| `recovery` | ligado, 3 falhas, 30 s | `enabled`, `crash_loop`, `stable_ms` |
| `psram` | `Buffers` | `Off`, `Buffers` ou `Stacks` |

## `StorageConfig`

| Campo | Padrão | Descrição |
|---|---|---|
| `fs` | partição `storage` em `/fs` | LittleFS. Formata se estiver vazia |
| `key` | `Nvs` | `None`: dispositivo sem chave |
| `key_file` | `bally.key` | Arquivo importado no boot |
| `sd` | sem cartão | `driver = tracekit::sd_card` inclui o suporte (cerca de 70 KB) |
| `app_volume` | nenhum | Volume montado pela aplicação |

## Erros

Os códigos do ESP-IDF passam sem alteração. Os da biblioteca:

| Código | Causa |
|---|---|
| `TRACEKIT_ERR_CONFIG` | Configuração inválida (nome vazio, link errado…) |
| `TRACEKIT_ERR_LINK_UNSUPPORTED` | Link fora do build ou inexistente no chip |
| `TRACEKIT_ERR_LINK_START` | O link não subiu (driver, Wi-Fi, NimBLE) |
| `TRACEKIT_ERR_MEMORY_BUDGET` | O preset não cabe na memória livre |
| `TRACEKIT_ERR_STORAGE` | O sistema de arquivos não montou |
| `TRACEKIT_ERR_NO_KEY` | O link exige chave e não há nenhuma |
| `TRACEKIT_ERR_BAD_KEY` | Arquivo de chave recusado |
| `TRACEKIT_ERR_BAD_TOPIC` | Declaração de tópico inválida |
| `TRACEKIT_ERR_BAD_COMMAND` | Nome repetido ou reservado, ou tabela cheia |
| `TRACEKIT_ERR_ALREADY_STARTED` | `begin()` chamado duas vezes |
| `TRACEKIT_ERR_NOT_IMPLEMENTED` | Recurso ainda não implementado |

`tracekit::err_name(code)` devolve o nome do código.

## Em qual task cada função roda

| Sua função | Task | Cuidado |
|---|---|---|
| `fill()`, `text()`, `bytes()` | comunicação | Rápida, sem bloquear. Com `Psram::Stacks`, não pode gravar na flash |
| `on_message`, `on_event`, `PeerTransport::send()` | comunicação | Idem |
| Comandos | shell | Podem demorar |
| `on_change()` | a que mudou o valor (shell, no `cfg -set`) | |
| `config()`, `settings()`, `commands()`, `topics()` | a do `begin()` | Chamadas uma vez |

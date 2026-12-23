# 06_recovery_s3

O exemplo mais completo: temperatura interna do chip e LED RGB da placa, por Wi-Fi cifrado,
com configurações salvas, economia de energia, PSRAM e atualização pela rede (recovery).

**Você precisa de:** uma **ESP32-S3 DevKitC-1 N16R8** (16 MB de flash, 8 MB de PSRAM), nada
ligado nela, e uma rede Wi-Fi de 2,4 GHz.

## Passos

1. Gere a chave (`python tools/provision_key.py`, que pergunta as
   senhas E e L) e copie o `bally.key` para `examples/06_recovery_s3/data/`.
2. Na mesma pasta, crie o `wifi.txt`, com uma rede por linha: `nome,senha`.
3. Grave. O `upload` leva a aplicação e o recovery:

   ```text
   pio run -d examples/06_recovery_s3 -t uploadfs
   pio run -d examples/06_recovery_s3 -t upload
   ```

4. No TraceView, adicione `tracekit-s3-demo` (TCP, `tracekit-s3-demo.local`, senha E).
5. Adicione um gráfico com o tópico `chip`. No terminal:

   ```text
   chip -temp
   led -rgb 0, 30, 0
   cfg -list
   cfg -set sample_ms, 1000
   ```

LED apagado? Na DevKitC-1 v1.1 ele fica em outro pino: `cfg -set led_pin, 38`.

## Experimentos

**Atualizar pela rede.** No TraceView, *File → Upload Firmware*. Pela linha de comando, envie
`btp -recovery` no terminal e depois:

```text
python tools/btp_ota.py tracekit-s3-demo.local examples/06_recovery_s3/.pio/build/esp32-s3/firmware.bin
```

**Falhas repetidas.** `demo -crash` derruba a aplicação de propósito. Três vezes seguidas, cada
uma antes de 30 s ligada, e a placa entra no recovery, à espera de um firmware.

**Economia de energia.** `cfg -set power_save, on` e, depois de um tempo, `btp -power`: mostra
quanto tempo o chip passou em cada modo.

## O que olhar no código

| Arquivo | Conteúdo |
|---|---|
| `main/main.cpp` | A classe `App` com `settings()`, `on_change()` e `publish()` por evento |
| `sdkconfig.defaults` | PSRAM e economia de energia |
| `platformio.ini` | Tabela de partições com recovery e o script que grava os dois firmwares |

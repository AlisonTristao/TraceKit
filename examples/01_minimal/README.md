# 01_minimal

O menor dispositivo possível: aparece no TraceView pelo nome, com um terminal e um tópico,
pela USB nativa da placa. Não precisa de chave nem de Wi-Fi.

**Você precisa de:** uma placa ESP32-S3 com a porta USB nativa (na DevKitC-1, a marcada `USB`).

## Passos

1. Grave, a partir da raiz do repositório:

   ```text
   pio run -d examples/01_minimal -t upload
   ```

2. Conecte a porta USB nativa ao PC.
3. No TraceView, adicione um dispositivo chamado `tracekit-minimal` (Serial, automático, sem chave).
4. Abra o terminal e teste:

   ```text
   help
   btp -status
   demo -hello Ana
   demo -progress 40
   ```

5. Adicione um gráfico com o tópico `uptime`, campo `seconds`: a linha sobe 1 por segundo.

## O que olhar no código

| Arquivo | Conteúdo |
|---|---|
| `main/btp/btp_device.h` | Nome e link do dispositivo |
| `main/btp/btp_commands.cpp` | Comandos `demo -hello` e `demo -progress` |
| `main/btp/btp_topics.cpp` | Tópico `uptime`, preenchido por uma função |
| `main/slow_job.h` | Tarefa demorada que informa o progresso sem depender da TraceKit |

## Se algo der errado

Os logs saem pela UART, não pela USB nativa: use a outra porta da placa
(`pio device monitor`, 115200) para ver o motivo da falha.

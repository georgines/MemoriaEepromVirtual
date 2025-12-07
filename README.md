# MemoriaEepromVirtual

Biblioteca em C++ pensada para Raspberry Pi Pico/Pico W (RP2040) que oferece uma EEPROM virtual extremamente simples. Toda a interface pública se resume a três operações: `armazenarDado`, `obterDado` e `salvarAlteracoes`. O foco está em armazenar pequenos blocos de configuração no trecho final da flash interna, sem dependências de APIs externas.

## Recursos principais
- **Minimiza** a API para três chamadas claras, facilitando a revisão de código em projetos embarcados.
- **Espelha** automaticamente um setor da flash em RAM durante a construção da classe, garantindo leitura rápida e escrita controlada.
- **Sincroniza** o buffer com a flash de forma segura, desabilitando interrupções apenas durante o trecho crítico do commit.
- **Valida** intervalos de leitura/escrita antes de tocar na memória, evitando corrupção por endereços incorretos.

## Requisitos
- Raspberry Pi Pico ou Pico W (RP2040).
- Pico SDK 2.2.0 ou superior.
- CMake 3.13+ e toolchain compatível com o SDK.

## Como adicionar ao projeto
1. Copie a pasta `MemoriaEepromVirtual` para a raiz do seu projeto.
2. No `CMakeLists.txt` principal inclua o subdiretório e linke a biblioteca:

```cmake
add_subdirectory(MemoriaEepromVirtual)

target_link_libraries(seu_alvo
    pico_stdlib
    MemoriaEepromVirtual
)
```

## Exemplo rápido
```cpp
#include "pico/stdlib.h"
#include "MemoriaEepromVirtual.h"

struct Registro {
    uint16_t contador = 0U;
};

int main() {
    stdio_init_all();

    MemoriaEepromVirtual memoria(512U);
    Registro registro{};

    bool leitura_ok = memoria.obterDado(0, registro);
    if (!leitura_ok) {
        registro.contador = 0U;
    }

    registro.contador++;
    memoria.armazenarDado(0, registro);
    memoria.salvarAlteracoes();

    printf("Valor armazenado: %u\n", static_cast<unsigned>(registro.contador));
    while (true) {
        tight_loop_contents();
    }
}
```

## Documentação da API
- `template <typename T> bool armazenarDado(int endereco, const T &origem)`: copia o objeto `origem` byte a byte para o buffer RAM e marca o setor para escrita futura. Retorna `false` se o endereço ultrapassar o espaço configurado ou se a memória não tiver sido inicializada.
- `template <typename T> bool obterDado(int endereco, T &destino) const`: transfere bytes do buffer para `destino`. Usa o mesmo intervalo verificado de `armazenarDado` e retorna `false` quando o acesso não é possível.
- `bool salvarAlteracoes()`: realiza o ciclo de apagar/programar do setor selecionado na flash somente quando houve alteração. Retorna `false` se a memória ainda não estiver pronta.

## Boas práticas
- Agrupe alterações em RAM e só chame `salvarAlteracoes()` após concluir um bloco lógico de escritas para reduzir o desgaste da flash.
- Garanta, em tempo de compilação, que o struct a ser gravado cabe na área reservada (ex.: `static_assert(sizeof(Registro) <= 512)`).
- Prefira tipos simples (inteiros, arrays fixos) e evite ponteiros ou recursos dinâmicos que dependam de construtores/destruidores.
- Se houver múltiplas tarefas (ex.: FreeRTOS), serialize o acesso com um mutex e deixe apenas uma tarefa responsável por chamar `salvarAlteracoes()`.
- Faça backup do setor reservado antes de reconfigurar o tamanho da área para não perder dados legados.
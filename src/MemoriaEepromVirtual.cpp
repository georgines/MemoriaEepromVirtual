#include "MemoriaEepromVirtual.h"

#include "hardware/regs/addressmap.h"
#include "hardware/sync.h"

MemoriaEepromVirtual::MemoriaEepromVirtual(size_t tamanho_desejado)
{
    bool iniciou = iniciarMemoria(tamanho_desejado);
    bool falhou = !iniciou;
    if (falhou) {
        finalizarMemoria();
    }
}

bool MemoriaEepromVirtual::iniciarMemoria(size_t tamanho_desejado)
{
    bool tamanho_vazio = tamanho_desejado == 0U;
    if (tamanho_vazio) {
        return false;
    }

    bool acima_do_limite = tamanho_desejado > TAMANHO_BUFFER_MAXIMO;
    if (acima_do_limite) {
        return false;
    }

    size_t tamanho_alinhado = alinharTamanhoFlash(tamanho_desejado);
    bool cabe_no_buffer = tamanho_alinhado <= TAMANHO_BUFFER_MAXIMO;
    if (!cabe_no_buffer) {
        return false;
    }

    uint32_t limite_superior = offsetFlash + static_cast<uint32_t>(tamanho_alinhado);
    bool dentro_da_flash = limite_superior <= PICO_FLASH_SIZE_BYTES;
    if (!dentro_da_flash) {
        return false;
    }

    tamanhoMemoria = tamanho_desejado;
    tamanhoAreaFlash = tamanho_alinhado;
    carregarBufferDaFlash();
    memoriaInicializada = true;
    precisaSalvar = false;
    return true;
}

void MemoriaEepromVirtual::finalizarMemoria()
{
    memoriaInicializada = false;
    precisaSalvar = false;
    tamanhoMemoria = 0U;
}

bool MemoriaEepromVirtual::memoriaEstaPronta() const
{
    return memoriaInicializada;
}

bool MemoriaEepromVirtual::salvarAlteracoes()
{
    bool memoria_pronta = memoriaInicializada;
    if (!memoria_pronta) {
        return false;
    }

    bool necessita_salvar = precisaSalvar;
    if (!necessita_salvar) {
        return true;
    }

    uint32_t tamanho_programacao = static_cast<uint32_t>(tamanhoAreaFlash);
    uint32_t endereco_base = offsetFlash;

    uint32_t estado_interrupcao = save_and_disable_interrupts();
    // Necessário pausar interrupções para garantir escrita atômica na flash.
    flash_range_erase(endereco_base, tamanho_programacao);
    flash_range_program(endereco_base, dadosMemoria.data(), tamanho_programacao);
    restore_interrupts(estado_interrupcao);

    precisaSalvar = false;
    return true;
}


bool MemoriaEepromVirtual::enderecoValido(int endereco) const
{
    bool endereco_negativo = endereco < 0;
    if (endereco_negativo) {
        return false;
    }

    size_t endereco_convertido = static_cast<size_t>(endereco);
    bool dentro_do_limite = endereco_convertido < tamanhoMemoria;
    if (!dentro_do_limite) {
        return false;
    }

    return true;
}

bool MemoriaEepromVirtual::intervaloValido(int endereco, size_t quantidade) const
{
    bool quantidade_zero = quantidade == 0U;
    if (quantidade_zero) {
        return false;
    }

    bool endereco_inicial_valido = enderecoValido(endereco);
    if (!endereco_inicial_valido) {
        return false;
    }

    size_t endereco_inicial = static_cast<size_t>(endereco);
    size_t capacidade_restante = tamanhoMemoria - endereco_inicial;
    bool cabe_intervalo = quantidade <= capacidade_restante;
    if (!cabe_intervalo) {
        return false;
    }

    return true;
}

size_t MemoriaEepromVirtual::alinharTamanhoFlash(size_t tamanho) const
{
    size_t tamanho_minimo = tamanho;
    bool menor_que_pagina = tamanho_minimo < TAMANHO_PAGINA_FLASH;
    if (menor_que_pagina) {
        tamanho_minimo = TAMANHO_PAGINA_FLASH;
    }

    size_t resto = tamanho_minimo % TAMANHO_SETOR_PADRAO;
    bool ja_alinhado = resto == 0U;
    if (ja_alinhado) {
        return tamanho_minimo;
    }

    size_t ajuste = TAMANHO_SETOR_PADRAO - resto;
    return tamanho_minimo + ajuste;
}

void MemoriaEepromVirtual::carregarBufferDaFlash()
{
    uint32_t endereco_xip = static_cast<uint32_t>(XIP_BASE) + offsetFlash;
    const uint8_t *origem_flash = reinterpret_cast<const uint8_t *>(endereco_xip);

    size_t indice = 0U;
    while (indice < tamanhoAreaFlash) {
        dadosMemoria[indice] = origem_flash[indice];
        ++indice;
    }

    size_t indice_limpeza = tamanhoAreaFlash;
    while (indice_limpeza < dadosMemoria.size()) {
        dadosMemoria[indice_limpeza] = 0U;
        ++indice_limpeza;
    }
}

void MemoriaEepromVirtual::marcarComoAlterado()
{
    precisaSalvar = true;
}

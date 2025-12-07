#ifndef MEMORIA_EEPROM_VIRTUAL_H
#define MEMORIA_EEPROM_VIRTUAL_H

#include <array>
#include <cstddef>
#include <cstdint>
#include "hardware/flash.h"

class MemoriaEepromVirtual {
public:
    static constexpr size_t TAMANHO_SETOR_PADRAO = FLASH_SECTOR_SIZE;
    static constexpr size_t TAMANHO_PAGINA_FLASH = FLASH_PAGE_SIZE;
    static constexpr size_t TAMANHO_BUFFER_MAXIMO = FLASH_SECTOR_SIZE * 2U;

    explicit MemoriaEepromVirtual(size_t tamanho_desejado = TAMANHO_SETOR_PADRAO);
    MemoriaEepromVirtual(const MemoriaEepromVirtual &) = delete;
    MemoriaEepromVirtual &operator=(const MemoriaEepromVirtual &) = delete;

    template <typename Tipo>
    bool armazenarDado(int endereco, const Tipo &dado);

    template <typename Tipo>
    bool obterDado(int endereco, Tipo &dado) const;

    bool salvarAlteracoes();

private:
    bool iniciarMemoria(size_t tamanho_desejado);
    void finalizarMemoria();
    bool memoriaEstaPronta() const;
    bool enderecoValido(int endereco) const;
    bool intervaloValido(int endereco, size_t quantidade) const;
    size_t alinharTamanhoFlash(size_t tamanho) const;
    void carregarBufferDaFlash();
    void marcarComoAlterado();

    std::array<uint8_t, TAMANHO_BUFFER_MAXIMO> dadosMemoria{};
    size_t tamanhoMemoria = 0U;
    size_t tamanhoAreaFlash = TAMANHO_SETOR_PADRAO;
    uint32_t offsetFlash = PICO_FLASH_SIZE_BYTES - static_cast<uint32_t>(TAMANHO_SETOR_PADRAO);
    bool memoriaInicializada = false;
    bool precisaSalvar = false;
};

template <typename Tipo>
bool MemoriaEepromVirtual::armazenarDado(int endereco, const Tipo &dado)
{
    bool memoria_pronta = memoriaEstaPronta();
    if (!memoria_pronta) {
        return false;
    }

    size_t quantidade_bytes = sizeof(Tipo);
    bool intervalo_disponivel = intervaloValido(endereco, quantidade_bytes);
    if (!intervalo_disponivel) {
        return false;
    }

    const uint8_t *dado_bruto = reinterpret_cast<const uint8_t *>(&dado);
    size_t indice = 0U;
    while (indice < quantidade_bytes) {
        int endereco_atual = endereco + static_cast<int>(indice);
        size_t indice_buffer = static_cast<size_t>(endereco_atual);
        dadosMemoria[indice_buffer] = dado_bruto[indice];
        ++indice;
    }

    marcarComoAlterado();
    return true;
}

template <typename Tipo>
bool MemoriaEepromVirtual::obterDado(int endereco, Tipo &dado) const
{
    bool memoria_pronta = memoriaEstaPronta();
    if (!memoria_pronta) {
        return false;
    }

    size_t quantidade_bytes = sizeof(Tipo);
    bool intervalo_disponivel = intervaloValido(endereco, quantidade_bytes);
    if (!intervalo_disponivel) {
        return false;
    }

    uint8_t *dado_bruto = reinterpret_cast<uint8_t *>(&dado);
    size_t indice = 0U;
    while (indice < quantidade_bytes) {
        int endereco_atual = endereco + static_cast<int>(indice);
        size_t indice_buffer = static_cast<size_t>(endereco_atual);
        dado_bruto[indice] = dadosMemoria[indice_buffer];
        ++indice;
    }

    return true;
}

#endif

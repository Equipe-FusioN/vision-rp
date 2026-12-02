# Vision RP (VRP)

[![SA-MP](https://shields.io)](https://sa-mp.mp)
[![YSI](https://shields.io)](https://github.com)
[![Licença](https://shields.io)](LICENSE)

O **Vision RP (VRP)** é um framework de Roleplay moderno, modular e **100% Headless** para o **SA-MP tradicional**, construído sobre a biblioteca **YSI 5.x**.

Inspirado na arquitetura de frameworks modernos, o VRP separa completamente a lógica de negócios, persistência de banco de dados e gerenciamento de estado da camada visual — dando total liberdade para você criar suas próprias interfaces usando TextDraws, Dialogs nativos ou bibliotecas customizadas.

---

## Principais Recursos

* **Arquitetura 100% Headless:** Zero TextDraws fixas, dialogs forçados ou mensagens poluindo o chat. O VRP entrega funções limpas (`VRP_...`) e callbacks customizadas (`VRP_On...`), deixando todo o visual (UI/UX) por conta do seu gamemode.
* **Sistemas Modernos de Gameplay:**
  * **Multi-Personagem & Metadados:** Limite configurável de personagens por conta, salvamento periódico automático e metadados dinâmicos (chave-valor) por personagem.
  * **Inventário por Peso e Slots:** Inspirado no OX Inventory, com suporte a limite de peso, empilhamento e metadados únicos por item (número de série, chaves de veículos, durabilidade).
  * **Veículos Persistentes e Garagens:** Posse de veículos, chaves físicas no inventário, consumo de combustível, porta-malas e salvamento no MySQL.
  * **Propriedades, Facções e Empregos Civis (Jobs):** Entradas/saídas dinâmicas, trancas, cofres, facções com hierarquia de cargos e salários, além de empregos civis por rotas/etapas com sistema de Nível e XP.
  * **Sistema Médico (Downed / EMS):** Estado de ferido/desacordado no local da queda com cronômetro de sangramento (`Bleedout`) e reanimação por paramédicos.
  * **Lojas, Crafting, Celular e Atividades Ilegais:** Catálogos de lojas públicas ou restritas por facção, bancadas de craft com receitas, backend de celular (contatos/SMS/chamadas), roubos com cooldown e desmanche de veículos.
* **Extensão de VoIP Opcional:** Módulo independente para **SAMPVoice** (`extensions/vrp_sampvoice.inc`) com voz por proximidade e frequências de rádio criptografadas, ativado por uma única `#define`.

---

## Requisitos e Dependências

O VRP foi projetado para ser instalado via **[sampctl](https://github.com)**, que baixa e resolve automaticamente todas as dependências necessárias:

* [pawn-lang/samp-stdlib](https://github.com)
* [pawn-lang/YSI-Includes (5.x)](https://github.com)
* [pBlueG/SA-MP-MySQL (R41-4)](https://github.com)
* [Y-Less/sscanf (v2.13.2+)](https://github.com)
* [Sreyas-Sreelal/samp-bcrypt (0.4.1)](https://github.com)
* *(Opcional)* [CyberMor/sampvoice](https://github.com) — Necessário apenas se `VRP_USE_SAMPVOICE` estiver ativado.

---

## Instalação

1. Certifique-se de ter o **sampctl** instalado na sua máquina.
2. Na raiz do repositório do seu servidor, inicialize um arquivo `pawn.json` (caso ainda não tenha):
   ```bash
   sampctl package init
   ```
3. Instale o **Vision RP** como dependência (substitua `SeuUsuario` pelo dono do repositório):
   ```bash
   sampctl package install SeuUsuario/vision-rp
   ```
4. Garanta que todos os pacotes foram baixados:
   ```bash
   sampctl package ensure
   ```
5. Importe o arquivo `schema.sql` presente na raiz deste repositório no seu banco de dados MySQL.

---

## Início Rápido

1. Crie o arquivo `mysql.ini` na **pasta raiz do seu servidor** (ao lado do `samp-server.exe`):

```ini
hostname = 127.0.0.1
username = root
password = 
database = vision_rp
port = 3306
auto_reconnect = true
pool_size = 2
```

*(Nota: O plugin MySQL R41+ exige que este arquivo esteja na raiz do servidor, não em `scriptfiles/`. Adicione `*.ini` ao seu `.gitignore` para manter suas credenciais privadas).*

2. No seu arquivo `.pwn` principal, defina o nome do arquivo de conexão e as configurações opcionais **antes** de incluir `<vrp>`:

```pawn
// 1. Nome do arquivo de configuração do MySQL na raiz do servidor (Opcional - padrão: "mysql.ini")
#define VRP_MYSQL_FILE          "mysql.ini"

// 2. Configurações do Framework (Sobrescritas opcionais)
#define VRP_MAX_CHARACTERS      (3)
#define VRP_DEFAULT_INV_WEIGHT  (30.0)
#define VRP_DEFAULT_INV_SLOTS   (25)
#define VRP_BLEEDOUT_TIME_SEC   (300)

// 3. Extensões Opcionais
// #define VRP_USE_SAMPVOICE    // Descomente para ativar voz por proximidade e rádio (SAMPVoice)

// 4. Incluir o Vision RP
#include <vrp>

main()
{
    print("Gamemode inicializado com o Vision RP Framework!");
}

// Exemplo: Reagindo ao carregamento de um personagem (Callback Headless)
public VRP_OnCharacterLoaded(playerid, characterId)
{
    // Desenhe sua HUD customizada, abra a dialog de seleção de spawn, etc.
    SendClientMessage(playerid, -1, "Personagem carregado! Escolha onde deseja nascer.");
    return 1;
}
```

---

## Visão Geral da Arquitetura

```text
vision-rp/
├── pawn.json                  # Manifesto do pacote e dependências
├── schema.sql                 # Estrutura completa das tabelas MySQL
├── vrp.inc                    # Ponto de entrada principal (Headless)
├── core/                      # Sistemas Fundamentais (Obrigatórios)
│   ├── database.inc           # Conexão MySQL via mysql_connect_file()
│   ├── logs.inc               # Logs internos no banco e Webhooks para Discord
│   ├── account.inc            # Autenticação com BCrypt, banimentos e staff (y_groups)
│   ├── character.inc          # Multi-personagem e timers de auto-save
│   ├── metadata.inc           # Metadados dinâmicos (Chave-Valor) do personagem
│   ├── economy.inc            # Carteira, conta bancária, transferências e faturas
│   ├── status.inc             # Simulação de fome, sede e estresse
│   └── interact.inc           # Pontos de interação (IsPlayerInRangeOfPoint + tecla F)
├── modules/                   # Módulos de Gameplay (Headless)
│   ├── inventory.inc          # Motor de inventário (Slots + Peso + Metadados)
│   ├── vehicles.inc           # Veículos persistentes, garagens, chaves, combustível e porta-malas
│   ├── properties.inc         # Casas, empresas, trancas e cofres
│   ├── factions.inc           # Organizações, cargos, serviço e salários
│   ├── jobs.inc               # Empregos civis por etapas/rotas com progressão de Nível e XP
│   ├── medical.inc            # Estado de ferido/desacordado (Downed), sangramento e reanimação
│   ├── shops.inc              # Lojas públicas ou restritas por facção
│   ├── crafting.inc           # Receitas e validação de materiais
│   ├── phone.inc              # Backend de contatos, SMS e histórico de chamadas
│   └── crime.inc              # Cooldowns de roubos, alertas policiais e desmanche
└── extensions/                # Extensões Opcionais
    └── vrp_voice.inc      # Voz por proximidade e canais de rádio (SAMPVoice)
```

---

## Como Contribuir

Contribuições, relatos de bugs e sugestões de melhorias são muito bem-vindos!
1. Faça um Fork do projeto.
2. Crie uma branch para sua funcionalidade (`git checkout -b feature/NovaFuncionalidade`).
3. Faça o commit das suas alterações (`git commit -m 'Adiciona NovaFuncionalidade'`).
4. Envie para a branch (`git push origin feature/NovaFuncionalidade`).
5. Open a Pull Request.

---

## Licença

Distribuído sob a **Licença MIT**. Veja o arquivo `LICENSE` para mais detalhes.

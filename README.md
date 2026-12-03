# Vision RP (VRP)

[![SA-MP](https://img.shields.io/badge/SA--MP-0.3.7-orange)](https://sa-mp.mp)
[![Open.mp](https://img.shields.io/badge/open.mp-blue)](https://open.mp)
[![Licença](https://img.shields.io/github/license/Equipe-FusioN/vision-rp)](https://github.com/Equipe-FusioN/vision-rp/blob/main/LICENSE)

O **Vision RP (VRP)** é um framework de Roleplay moderno, modular e **100% Headless** para o **SA-MP**, construído sobre a biblioteca **YSI 5.x**.

Inspirado na arquitetura de frameworks modernos, o VRP separa completamente a lógica de negócios, persistência de banco de dados e gerenciamento de estado da camada visual — dando total liberdade para você criar suas próprias interfaces usando TextDraws, Dialogs nativos ou bibliotecas customizadas.

> **Documentação:** Acesse a **[Wiki do Vision RP](https://github.com/Equipe-FusioN/vision-rp/wiki)** para guias detalhados de instalação, configuração e referência completa de todas as funções e callbacks

---

## Principais Recursos

* **Arquitetura 100% Headless:** Zero TextDraws fixas ou dialogs forçados. O VRP entrega funções limpas em inglês (`VRP_...`) e callbacks customizadas (`VRP_On...`), deixando todo o visual (UI/UX) por conta do seu gamemode.
* **Modularidade com YSI:** Desenvolvido utilizando `y_hooks`, `y_inline`, `y_iterate`, `y_timers`, `y_commands`, `y_groups` e `y_va` para um código desacoplado, limpo e de alta performance.
* **Sistemas Modernos de Gameplay:**
  * **Mensagens & Notificações Headless:** Sistema de notificações estilo Toast (`VRP_Notify`) interceptável por TextDraws (com fallback automático no chat), mensagens por proximidade para RP (`/me`, `/do`, fala local) e canais de grupos/organizações/staff.
  * **Administração & Moderação:** Modo Admin (`AdminDuty`), banimentos temporários ou permanentes, advertências (`Warns`), prisão administrativa (`Admin Jail`) e sistema de reports/chamados.
  * **Inventário por Peso e Slots + Drop:** Limite de peso, empilhamento, metadados únicos por item e suporte a itens jogados no chão.
  * **Veículos, Garagens & Pátio:** Veículos persistentes no MySQL, chaves físicas no inventário, consumo de combustível, porta-malas, garagens públicas/privadas/organização e apreensão de veículos.
  * **Organizações, Empregos & Polícia:** Organizações com hierarquia de cargos e salários, empregos civis por rotas/etapas com progressão de Nível/XP, além de mecânicas policiais (algemas, escolta, prisão com timer persistente e ficha criminal/MDT).
  * **Sistema Médico:** Estado de ferido/desacordado no local da queda com cronômetro de sangramento (`Bleedout`) e reanimação por paramédicos.
  * **Propriedades, Lojas, Crafting, Aparência, Celular & Crime:** Casas/empresas com trancas e cofres, lojas públicas ou restritas por facção, bancadas de craft, skin e acessórios anexados persistentes, backend de celular (contatos/SMS/chamadas), roubos com cooldown e desmanche de veículos.
* **Extensão de VoIP Opcional:** Módulo independente para **SAMPVoice** (`extensions/vrp_voice.inc`) com voz por proximidade e frequências de rádio criptografadas, ativado por uma única `#define`.

---

## Requisitos e Dependências

O VRP foi projetado para ser instalado via **[sampctl](https://github.com/Southclaws/sampctl)**, que baixa e resolve automaticamente todas as dependências necessárias:

* [pawn-lang/YSI-Includes (5.x)](https://github.com/pawn-lang/YSI-Includes)
* [pBlueG/SA-MP-MySQL (R41-4)](https://github.com/pBlueG/SA-MP-MySQL)
* [Y-Less/sscanf (v2.13.2+)](https://github.com/Y-Less/sscanf)
* [Sreyas-Sreelal/samp-bcrypt (0.4.1)](https://github.com/Sreyas-Sreelal/samp-bcrypt)
* *(Opcional)* [CyberMor/sampvoice](https://github.com/CyberMor/sampvoice) — Necessário apenas se `VRP_USE_SAMPVOICE` estiver ativado.

---

## Instalação

1. Certifique-se de ter o **sampctl** instalado na sua máquina.
2. Na raiz do repositório do seu servidor, inicialize um arquivo `pawn.json` (caso ainda não tenha):
   ```bash
   sampctl init
   ```
3. Instale o **Vision RP** como dependência:
   ```bash
   sampctl install Equipe-FusioN/vision-rp
   ```
4. Garanta que todos os pacotes foram baixados:
   ```bash
   sampctl ensure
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
server_port = 3306
auto_reconnect = true
pool_size = 2
```

*(Nota: O plugin MySQL R41+ exige que este arquivo esteja na raiz do servidor, não em `scriptfiles/`. Adicione `*.ini` ao seu `.gitignore` para manter suas credenciais privadas).*

2. No seu arquivo `.pwn` principal, defina o nome do arquivo de conexão e as configurações opcionais **antes** de incluir `<vrp>`:

```pawn
// 1. Nome do arquivo de configuração do MySQL na raiz do servidor (Opcional - padrão: "mysql.ini")
#define VRP_MYSQL_FILE          "mysql.ini"

// 2. Configurações do Framework (Sobrescritas opcionais)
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
    VRP_Notify(playerid, VRP_NOTIFY_SUCCESS, 4000, "Personagem carregado! Escolha onde deseja nascer.");
    return 1;
}
```

---

## Modelo de Conta e Personagem

O VRP utiliza uma relação **1:1**: uma conta possui no máximo um personagem. O `username` da conta é também o nome persistido do personagem e permanece único. O `account_id` e o `character_id` continuam sendo identificadores internos para relacionamentos no banco; o nome não substitui as chaves primárias.

O framework fornece operações headless para o gamemode integrar ao fluxo que desejar:

As APIs de moderação que recebem apenas IDs de conta/personagem são operações de backend: o gamemode deve validar o nível, o estado de serviço e a identidade do administrador antes de chamá-las. O framework não cria comandos administrativos nem decide quem pode executar as ações do servidor. As operações de reivindicar/fechar reports validam internamente a conta e o nível administrativo do jogador informado.

- `VRP_CheckAccount(playerid, username)` consulta se a conta existe e responde em `VRP_OnAccountChecked`.
- `VRP_RegisterAccount(playerid, username, password, email)` registra a conta e dispara `VRP_OnAccountRegistered` e `VRP_OnAccountLogged` em caso de sucesso.
- `VRP_LoginAccount(playerid, username, password)` autentica a conta sem expor o hash bcrypt ao gamemode.
- Após autenticar, o gamemode pode chamar `VRP_LoadCharacter(playerid)`. Se ainda não houver personagem, o framework dispara `VRP_OnCharacterNotFound`; o gamemode decide se e como solicitar a criação. Se o nome da conta já estiver em uso por outro jogador conectado e o SA-MP não permitir aplicá-lo, o framework dispara `VRP_OnCharacterLoadFailed`.
- `VRP_OnCharacterLoaded` indica que os dados-base do personagem foram carregados. Os módulos que dependem de consultas próprias continuam carregando de forma assíncrona. Para operações financeiras, aguarde `VRP_OnEconomyLoaded(playerid, characterId)` ou consulte `VRP_IsEconomyLoaded(playerid)`; getters e operações de saldo não ficam disponíveis antes desse callback.
- Para dados de módulos, aguarde os callbacks específicos antes de usá-los: `VRP_OnInventoryLoaded` / `VRP_IsInventoryLoaded`, `VRP_OnMetadataLoaded` / `VRP_IsMetadataLoaded` e `VRP_OnStatusLoaded` / `VRP_IsStatusLoaded`. Itens concedidos enquanto o inventário ainda carrega ficam em uma fila temporária; falhas por falta de espaço são notificadas em `VRP_OnInventoryPendingItemFailed`. Para facções, empregos e acessórios, use `VRP_OnPlayerFactionLoaded` / `VRP_IsPlayerFactionLoaded`, `VRP_OnPlayerJobsLoaded` / `VRP_IsPlayerJobsLoaded` e `VRP_OnCharacterAccessoriesLoaded` / `VRP_AreCharacterAccessoriesLoaded` antes de consultar ou alterar esses estados. O estado de prisão policial também é assíncrono: aguarde `VRP_OnPlayerPoliceJailLoaded` ou consulte `VRP_IsPlayerPoliceJailLoaded` antes de alterar ou usar o tempo de prisão. As propriedades também carregam do banco: aguarde `VRP_OnPropertiesLoaded` / `VRP_ArePropertiesLoaded`; para o baú de uma propriedade, aguarde `VRP_OnPropertyStorageLoaded(propId)` ou consulte `VRP_IsPropertyStorageLoaded(propId)`. O porta-malas de cada veículo também tem carregamento próprio: aguarde `VRP_OnVehicleTrunkLoaded(vrpVehId, gameVehId)` ou consulte `VRP_IsVehicleTrunkLoaded(vrpVehId)` antes de listar ou alterar seus itens.
- `VRP_TransferBank(fromPlayer, toPlayer, amount, reason)` agenda uma transferência atômica no banco. O retorno `true` indica que a operação foi enfileirada, não que o saldo já foi alterado; o resultado é informado em `VRP_OnBankTransferResult(fromPlayer, toPlayer, amount, success)`. Criação e pagamento de faturas, compra de propriedade e liberação de veículo apreendido também são assíncronos: acompanhe `VRP_OnInvoiceCreationResult`, `VRP_OnInvoicePaymentResult`, `VRP_OnPropertyPurchaseResult` e `VRP_OnVehicleReleaseResult` para saber se cada operação foi concluída.
- `VRP_GiveItemAsync(playerid, itemName, amount, metadata, requestId)` concede um item com confirmação de persistência; o resultado chega em `VRP_OnInventoryAsyncGiveResult(playerid, requestId, sessionToken, characterId, success)`. Durante a gravação, outras mutações do inventário do jogador ficam bloqueadas.
- `VRP_GiveItem` e `VRP_RemoveItemFromSlot` atualizam o cache de forma otimista e enfileiram a persistência; falhas restauram o slot anterior. Enquanto a gravação está pendente, novas mutações retornam falha. O resultado é informado por `VRP_OnInventoryMutationResult(playerid, characterId, slot, success)`, e `VRP_OnInventoryUpdated` é chamado após a confirmação ou reversão.
- `VRP_SetMetadata` também aguarda a confirmação do MySQL; em caso de falha, restaura o valor anterior (ou remove a chave recém-criada). O resultado chega em `VRP_OnMetadataMutationResult(playerid, key, success)`; novas alterações de metadados ficam bloqueadas enquanto uma gravação está pendente.
- `VRP_SetPlayerJob` e `VRP_SetPlayerFaction` aguardam a confirmação do MySQL antes de emitir os callbacks de mudança; em caso de erro, restauram o estado anterior. Use `VRP_OnPlayerJobChangeResult` e `VRP_OnPlayerFactionChangeResult` para receber o resultado definitivo. `VRP_CompleteJobTask` usa a procedure `vrp_complete_job_task` para gravar XP/nível e pagamento na mesma transação InnoDB; ambos são confirmados juntos ou revertidos juntos. A procedure é criada pelo `schema.sql`, então instalações existentes precisam reimportar/instalar essa rotina antes de atualizar o gamemode. Acompanhe `VRP_OnJobTaskResult` e `VRP_OnJobTaskCompleted`.
- `VRP_SaveOwnedVehicle` agora confirma a gravação por `VRP_OnVehicleSaveResult(vrpVehId, success)`. `VRP_DespawnOwnedVehicle` aguarda essa confirmação antes de destruir o veículo e chamar `VRP_OnVehicleDespawned`.
- `VRP_PutItemInTrunk` e `VRP_TakeItemFromTrunk` retornam quando a operação é enfileirada; o resultado definitivo chega em `VRP_OnVehicleTrunkMutationResult(vrpVehId, slot, success)`. Enquanto há uma alteração pendente, o baú do veículo fica bloqueado.
- `VRP_PutItemInPropertyStorage` confirma a gravação antes de chamar `VRP_OnPropertyStorageUpdated`; o resultado de cada tentativa também chega em `VRP_OnPropertyStorageMutationResult(propId, slot, success)`. `VRP_TakeItemFromPropertyStorage` usa a procedure `vrp_take_property_item` para transferir o item e atualizar o baú na mesma transação InnoDB; a procedure valida também a propriedade e o slot de destino.
- `VRP_AddPhoneContact` e `VRP_SendPhoneSMS` enfileiram a gravação e informam o resultado em `VRP_OnPhoneContactSaved` e `VRP_OnPhoneSMSStored`; a notificação de SMS ao destinatário online só ocorre após a confirmação da persistência.
- `VRP_JailPlayer` altera o estado local e dispara `VRP_OnPlayerJailed` somente após confirmação do UPDATE; use `VRP_OnPlayerJailMutationResult` para acompanhar o resultado. A soltura também aguarda a confirmação de `jail_time_sec = 0`. `VRP_AddCriminalRecord` dispara `VRP_OnCriminalRecordAdded` somente após o INSERT confirmado e informa o resultado em `VRP_OnCriminalRecordAddResult`.
- `VRP_BuyShopItem(playerid, shopId, slot, amount, useBank)` também é assíncrona: o retorno `1` significa que a compra foi enfileirada, não concluída. O item só é concedido após o débito ser confirmado no MySQL e a compra só é reportada como concluída depois que a gravação do item no inventário também for confirmada; acompanhe `VRP_OnShopItemPurchaseResult(playerid, shopId, itemName, amount, totalPrice, success)`. Compras simultâneas do mesmo jogador são bloqueadas enquanto a operação está pendente. `VRP_OnShopItemPurchased` é disparada somente após a concessão do item. A apreensão de veículos também confirma a gravação antes de disparar `VRP_OnVehicleImpounded`; use `VRP_OnVehicleImpoundResult(vehDbId, success)` para acompanhar o resultado. A lavagem de dinheiro também confirma a atualização atômica de saldo e informa o resultado em `VRP_OnMoneyLaunderingResult(playerid, dirtyAmount, cleanReceived, feeAmount, success)`.
- `VRP_SaveCharacter(playerid)` agenda a persistência da posição e estado do personagem; o callback `VRP_OnCharacterSaved(playerid, characterId)` é disparado somente após confirmação do MySQL, e `VRP_OnCharacterSaveResult(playerid, characterId, success)` informa também falhas. Enquanto uma gravação está pendente, uma nova gravação do mesmo personagem não é enfileirada. A persistência dos atributos de status disparada por esse callback também tem confirmação própria em `VRP_OnStatusSaved(playerid, characterId, success)`.
- `VRP_CreateCharacter(playerid, skin, x, y, z, angle)` cria o personagem com o nome da conta. O framework não fornece diálogos, telas, comandos de entrada ou fluxo de spawn.

A API antiga de seleção/listagem de múltiplos personagens foi removida. O ID do personagem continua disponível por `VRP_GetCharacterID` para uso interno e para as relações dos módulos.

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
│   ├── messages.inc           # Notificações headless (Toast), chat de proximidade e canais
│   ├── account.inc            # Autenticação com BCrypt, banimentos e staff (y_groups)
│   ├── admin.inc              # AdminDuty, bans temporários/permanentes, warns, jail e reports
│   ├── character.inc          # Personagem único por conta e timers de auto-save
│   ├── metadata.inc           # Metadados dinâmicos (Chave-Valor) do personagem
│   ├── economy.inc            # Carteira, conta bancária, transferências e faturas
│   ├── status.inc             # Simulação de fome, sede e estresse
│   └── interact.inc           # Pontos de interação (IsPlayerInRangeOfPoint + tecla F)
├── modules/                   # Módulos de Gameplay (Headless)
│   ├── inventory.inc          # Motor de inventário (Slots + Peso + Metadados)
│   ├── drops.inc              # Itens jogados no chão e coleta por proximidade
│   ├── vehicles.inc           # Veículos persistentes, chaves, combustível e porta-malas
│   ├── garages.inc            # Garagens públicas/privadas/facção e pátio de apreensão (Impound)
│   ├── properties.inc         # Casas, empresas, trancas e cofres
│   ├── factions.inc           # Organizações, cargos, serviço e salários
│   ├── jobs.inc               # Empregos civis por etapas/rotas com progressão de Nível e XP
│   ├── police.inc             # Algemas, escolta, prisão com timer persistente e ficha criminal (MDT)
│   ├── medical.inc            # Estado de ferido/desacordado (Downed), sangramento e reanimação
│   ├── shops.inc              # Lojas públicas ou restritas por facção
│   ├── crafting.inc           # Receitas e validação de materiais
│   ├── appearance.inc         # Skins e acessórios anexados (AttachedObjects) persistentes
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
5. Abra um Pull Request.

---

## Licença

Distribuído sob a **Licença MIT**. Veja o arquivo `LICENSE` para mais detalhes.

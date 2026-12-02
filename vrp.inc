#if defined _vrp_included
	#endinput
#endif
#define _vrp_included

// Bibliotecas Base
#include <a_samp>
#include <a_mysql>
#include <sscanf2>
#include <samp_bcrypt>

#if !defined IsValidVehicle
    native IsValidVehicle(vehicleid);
#endif

// YSI 5.x Core
#if !defined CGEN_MEMORY
	#define CGEN_MEMORY             (50000)
#endif

#include <YSI_Coding\y_hooks>
#include <YSI_Coding\y_inline>
#include <YSI_Coding\y_timers>
#include <YSI_Data\y_iterate>
#include <YSI_Visual\y_commands>
#include <YSI_Players\y_groups>
#include <YSI_Coding\y_va>

// Configurações Padrão (Sobrescritas pelo gamemode antes do #include <vrp>)
#if !defined VRP_MYSQL_FILE
	#define VRP_MYSQL_FILE          "mysql.ini"
#endif

#if !defined VRP_MAX_CHARACTERS
	#define VRP_MAX_CHARACTERS      (3)
#endif

#if !defined VRP_AUTOSAVE_INTERVAL
	#define VRP_AUTOSAVE_INTERVAL   (300000) // 5 minutos em ms
#endif

#if !defined VRP_STARTING_CASH
	#define VRP_STARTING_CASH           (500)
#endif

#if !defined VRP_STARTING_BANK
	#define VRP_STARTING_BANK           (2500)
#endif

#if !defined VRP_STATUS_TICK_INTERVAL
	#define VRP_STATUS_TICK_INTERVAL    (60000) // 1 minuto em ms
#endif

#if !defined VRP_MAX_INTERACT_POINTS
	#define VRP_MAX_INTERACT_POINTS     (512)
#endif

#if !defined VRP_MAX_REGISTERED_ITEMS
	#define VRP_MAX_REGISTERED_ITEMS    (256)
#endif

#if !defined VRP_DEFAULT_INV_SLOTS
	#define VRP_DEFAULT_INV_SLOTS       (25)
#endif

#if !defined VRP_DEFAULT_INV_WEIGHT
	#define VRP_DEFAULT_INV_WEIGHT      (30.0)
#endif

#if !defined VRP_MAX_OWNED_VEHICLES
	#define VRP_MAX_OWNED_VEHICLES      (500)
#endif

#if !defined VRP_VEHICLE_TRUNK_SLOTS
	#define VRP_VEHICLE_TRUNK_SLOTS     (15)
#endif

#if !defined VRP_FUEL_TICK_INTERVAL
	#define VRP_FUEL_TICK_INTERVAL      (15000) // 15 segundos em ms
#endif

#if !defined VRP_MAX_PROPERTIES
	#define VRP_MAX_PROPERTIES          (300)
#endif

#if !defined VRP_MAX_FACTIONS
	#define VRP_MAX_FACTIONS            (32)
#endif

#if !defined VRP_MAX_FACTION_RANKS
	#define VRP_MAX_FACTION_RANKS       (10)
#endif

#if !defined VRP_PAYCHECK_INTERVAL
	#define VRP_PAYCHECK_INTERVAL       (1800000) // 30 minutos em ms
#endif

#if !defined VRP_MAX_CRAFT_RECIPES
	#define VRP_MAX_CRAFT_RECIPES       (128)
#endif

#if !defined VRP_MAX_RECIPE_INGREDIENTS
	#define VRP_MAX_RECIPE_INGREDIENTS  (6)
#endif

#if !defined VRP_MAX_ROBBERY_POINTS
	#define VRP_MAX_ROBBERY_POINTS      (64)
#endif

#if !defined VRP_MAX_JOBS
	#define VRP_MAX_JOBS                (32)
#endif

#if !defined VRP_BLEEDOUT_TIME_SEC
	#define VRP_BLEEDOUT_TIME_SEC       (300) // 5 minutos para sangrar até morrer
#endif

#if !defined VRP_MAX_SHOPS
	#define VRP_MAX_SHOPS               (64)
#endif

#if !defined VRP_MAX_SHOP_ITEMS
	#define VRP_MAX_SHOP_ITEMS          (32)
#endif

#if !defined VRP_MAX_REPORTS
	#define VRP_MAX_REPORTS             (64)
#endif

#if !defined VRP_MAX_GARAGES
	#define VRP_MAX_GARAGES             (64)
#endif

#if !defined VRP_MAX_GROUND_DROPS
	#define VRP_MAX_GROUND_DROPS        (256)
#endif

#if !defined VRP_MAX_ATTACHED_ACCESSORIES
	#define VRP_MAX_ATTACHED_ACCESSORIES (10) // Limite nativo de slots de AttachedObject do SA-MP (0 a 9)
#endif

#if !defined VRP_PROPERTY_STORAGE_SLOTS
	#define VRP_PROPERTY_STORAGE_SLOTS  (30)
#endif

// Fundação (Core)
#include "core/database.inc"
#include "core/logs.inc"
#include "core/account.inc"
#include "core/character.inc"
#include "core/admin.inc"
#include "core/metadata.inc"
#include "core/economy.inc"
#include "core/status.inc"
#include "core/interact.inc"

// Gameplay (Modules)
#include "modules/factions.inc"
#include "core/messages.inc"      // <-- Fica aqui pois depende de character.inc, account.inc e factions.inc
#include "modules/inventory.inc"
#include "modules/shops.inc"
#include "modules/vehicles.inc"
#include "modules/properties.inc"
#include "modules/jobs.inc"
#include "modules/crafting.inc"
#include "modules/phone.inc"
#include "modules/crime.inc"
#include "modules/medical.inc"
#include "modules/police.inc"
#include "modules/garages.inc"
#include "modules/drops.inc"
#include "modules/appearance.inc"

// Extensão Opcional: Voice
#if defined VRP_USE_SAMPVOICE
	#include "extensions/vrp_voice.inc"
#endif

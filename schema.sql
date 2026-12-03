-- Vision RP (VRP) - esquema completo para instalações novas.
-- Importe este arquivo uma vez em um banco MySQL vazio.
-- O framework usa InnoDB e utf8mb4 em todas as tabelas.
--
-- Modelo de identidade:
--   1 conta -> no máximo 1 personagem.
--   vrp_accounts.username é o nome público do personagem.
--   account_id e character_id continuam sendo as chaves internas.
--
-- A ordem abaixo respeita as dependências das chaves estrangeiras.

-- ============================================================================
-- 1. Identidade e personagem
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_accounts` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `username` VARCHAR(24) NOT NULL,
  `password_hash` VARCHAR(64) NOT NULL,
  `email` VARCHAR(128) NOT NULL DEFAULT '',
  `admin_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `vip_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `is_banned` TINYINT(1) NOT NULL DEFAULT 0,
  `ban_reason` VARCHAR(128) NOT NULL DEFAULT '',
  `ban_expires_at` INT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_username` (`username`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_characters` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `name` VARCHAR(24) NOT NULL,
  `skin` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `pos_x` FLOAT NOT NULL DEFAULT 0.0,
  `pos_y` FLOAT NOT NULL DEFAULT 0.0,
  `pos_z` FLOAT NOT NULL DEFAULT 3.0,
  `pos_a` FLOAT NOT NULL DEFAULT 0.0,
  `interior` INT NOT NULL DEFAULT 0,
  `vw` INT NOT NULL DEFAULT 0,
  `health` FLOAT NOT NULL DEFAULT 100.0,
  `armour` FLOAT NOT NULL DEFAULT 0.0,
  `cash` INT NOT NULL DEFAULT 500,
  `bank` INT NOT NULL DEFAULT 2500,
  `dirty_money` INT UNSIGNED NOT NULL DEFAULT 0,
  `hunger` FLOAT NOT NULL DEFAULT 100.0,
  `thirst` FLOAT NOT NULL DEFAULT 100.0,
  `stress` FLOAT NOT NULL DEFAULT 0.0,
  `faction_id` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `faction_rank` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `job_id` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `admin_jail_sec` INT UNSIGNED NOT NULL DEFAULT 0,
  `jail_time_sec` INT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_character_account` (`account_id`),
  UNIQUE KEY `uk_char_name` (`name`),
  CONSTRAINT `fk_char_account`
    FOREIGN KEY (`account_id`) REFERENCES `vrp_accounts` (`id`)
    ON DELETE CASCADE,
  CONSTRAINT `fk_character_account_name`
    FOREIGN KEY (`name`) REFERENCES `vrp_accounts` (`username`)
    ON UPDATE CASCADE ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 2. Dados persistentes vinculados ao personagem
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_character_metadata` (
  `character_id` INT UNSIGNED NOT NULL,
  `meta_key` VARCHAR(32) NOT NULL,
  `meta_value` VARCHAR(128) NOT NULL,
  PRIMARY KEY (`character_id`, `meta_key`),
  CONSTRAINT `fk_meta_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_character_inventory` (
  `character_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `item_name` VARCHAR(32) NOT NULL,
  `amount` INT UNSIGNED NOT NULL DEFAULT 1,
  `metadata` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`character_id`, `slot`),
  CONSTRAINT `fk_inv_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_character_jobs` (
  `character_id` INT UNSIGNED NOT NULL,
  `job_name` VARCHAR(32) NOT NULL,
  `level` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `xp` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`character_id`, `job_name`),
  CONSTRAINT `fk_job_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_character_accessories` (
  `character_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `model_id` INT NOT NULL,
  `bone_id` TINYINT UNSIGNED NOT NULL,
  `offset_x` FLOAT NOT NULL DEFAULT 0.0,
  `offset_y` FLOAT NOT NULL DEFAULT 0.0,
  `offset_z` FLOAT NOT NULL DEFAULT 0.0,
  `rot_x` FLOAT NOT NULL DEFAULT 0.0,
  `rot_y` FLOAT NOT NULL DEFAULT 0.0,
  `rot_z` FLOAT NOT NULL DEFAULT 0.0,
  `scale_x` FLOAT NOT NULL DEFAULT 1.0,
  `scale_y` FLOAT NOT NULL DEFAULT 1.0,
  `scale_z` FLOAT NOT NULL DEFAULT 1.0,
  PRIMARY KEY (`character_id`, `slot`),
  CONSTRAINT `fk_acc_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 3. Economia e registros financeiros
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_invoices` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `target_char_id` INT UNSIGNED NOT NULL,
  `sender_char_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `amount` INT UNSIGNED NOT NULL,
  `title` VARCHAR(64) NOT NULL,
  `is_paid` TINYINT(1) NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_target_char` (`target_char_id`),
  CONSTRAINT `fk_invoice_char`
    FOREIGN KEY (`target_char_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_bank_transactions` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `character_id` INT UNSIGNED NOT NULL,
  `type` ENUM('credit', 'debit') NOT NULL,
  `amount` INT UNSIGNED NOT NULL,
  `description` VARCHAR(64) NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_tx_character` (`character_id`),
  CONSTRAINT `fk_tx_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 4. Veículos e porta-malas
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_vehicles` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `owner_char_id` INT UNSIGNED NOT NULL,
  `model` SMALLINT UNSIGNED NOT NULL,
  `plate` VARCHAR(12) NOT NULL,
  `color1` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `color2` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `fuel` FLOAT NOT NULL DEFAULT 100.0,
  `is_impounded` TINYINT(1) NOT NULL DEFAULT 0,
  `impound_fine` INT UNSIGNED NOT NULL DEFAULT 0,
  `paintjob` TINYINT NOT NULL DEFAULT 3,
  `health` FLOAT NOT NULL DEFAULT 1000.0,
  `mods` VARCHAR(128) NOT NULL DEFAULT '',
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_plate` (`plate`),
  KEY `idx_veh_owner` (`owner_char_id`),
  CONSTRAINT `fk_veh_character`
    FOREIGN KEY (`owner_char_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_vehicle_trunks` (
  `vehicle_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `item_name` VARCHAR(32) NOT NULL,
  `amount` INT UNSIGNED NOT NULL DEFAULT 1,
  `metadata` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`vehicle_id`, `slot`),
  CONSTRAINT `fk_trunk_vehicle`
    FOREIGN KEY (`vehicle_id`) REFERENCES `vrp_vehicles` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 5. Propriedades e armazenamento
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_properties` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  -- owner_char_id = 0 representa uma propriedade sem proprietário.
  `owner_char_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `name` VARCHAR(48) NOT NULL,
  `price` INT UNSIGNED NOT NULL DEFAULT 50000,
  `safe_cash` INT UNSIGNED NOT NULL DEFAULT 0,
  `ext_x` FLOAT NOT NULL,
  `ext_y` FLOAT NOT NULL,
  `ext_z` FLOAT NOT NULL,
  `int_x` FLOAT NOT NULL,
  `int_y` FLOAT NOT NULL,
  `int_z` FLOAT NOT NULL,
  `interior` INT NOT NULL DEFAULT 0,
  `vw` INT NOT NULL DEFAULT 1,
  PRIMARY KEY (`id`),
  KEY `idx_property_owner` (`owner_char_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_property_storage` (
  `property_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `item_name` VARCHAR(32) NOT NULL,
  `amount` INT UNSIGNED NOT NULL DEFAULT 1,
  `metadata` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`property_id`, `slot`),
  CONSTRAINT `fk_storage_property`
    FOREIGN KEY (`property_id`) REFERENCES `vrp_properties` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 6. Telefone
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_phone_contacts` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `character_id` INT UNSIGNED NOT NULL,
  `contact_name` VARCHAR(32) NOT NULL,
  `contact_number` VARCHAR(16) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_phone_char` (`character_id`),
  CONSTRAINT `fk_contact_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_phone_messages` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `sender_number` VARCHAR(16) NOT NULL,
  `receiver_number` VARCHAR(16) NOT NULL,
  `message` VARCHAR(256) NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_receiver_num` (`receiver_number`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 7. Administração, moderação e auditoria
-- ============================================================================

CREATE TABLE IF NOT EXISTS `vrp_account_warns` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `admin_account_id` INT UNSIGNED NOT NULL,
  `reason` VARCHAR(128) NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_warn_account` (`account_id`),
  CONSTRAINT `fk_warn_account`
    FOREIGN KEY (`account_id`) REFERENCES `vrp_accounts` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_criminal_records` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `character_id` INT UNSIGNED NOT NULL,
  `officer_char_id` INT UNSIGNED NOT NULL,
  `offense` VARCHAR(128) NOT NULL,
  `fine_amount` INT UNSIGNED NOT NULL DEFAULT 0,
  `jail_seconds` INT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_record_char` (`character_id`),
  CONSTRAINT `fk_record_character`
    FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_logs` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `category` VARCHAR(32) NOT NULL,
  `message` TEXT NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_category` (`category`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- ============================================================================
-- 8. Operações atômicas do framework
-- ============================================================================
-- Conclui uma tarefa de emprego em uma única transação: XP/nível e pagamento
-- são confirmados juntos ou revertidos juntos. Recriar a rotina permite que
-- instalações limpas recebam sempre a definição vigente.
DROP PROCEDURE IF EXISTS `vrp_complete_job_task`;
DELIMITER $$
CREATE PROCEDURE `vrp_complete_job_task`(
  IN p_character_id INT UNSIGNED,
  IN p_job_name VARCHAR(32),
  IN p_level SMALLINT UNSIGNED,
  IN p_xp INT UNSIGNED,
  IN p_payout INT UNSIGNED
)
proc: BEGIN
  DECLARE v_character_id INT UNSIGNED DEFAULT NULL;
  DECLARE EXIT HANDLER FOR SQLEXCEPTION
  BEGIN
    ROLLBACK;
    SELECT 0 AS success;
  END;

  START TRANSACTION;

  SELECT `id` INTO v_character_id
    FROM `vrp_characters`
    WHERE `id` = p_character_id
    FOR UPDATE;

  IF v_character_id IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Character not found';
  END IF;

  IF p_payout > 0 THEN
    UPDATE `vrp_characters`
      SET `cash` = `cash` + p_payout
      WHERE `id` = p_character_id
        AND `cash` <= 2147483647 - p_payout;
    IF ROW_COUNT() = 0 THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Cash balance limit reached';
    END IF;
  END IF;

  INSERT INTO `vrp_character_jobs` (`character_id`, `job_name`, `level`, `xp`)
    VALUES (p_character_id, p_job_name, p_level, p_xp)
    ON DUPLICATE KEY UPDATE `level` = p_level, `xp` = p_xp;

  COMMIT;
  SELECT 1 AS success;
END$$
DELIMITER ;

DROP PROCEDURE IF EXISTS `vrp_take_property_item`;
DELIMITER $$
CREATE PROCEDURE `vrp_take_property_item`(
  IN p_character_id INT UNSIGNED,
  IN p_property_id INT UNSIGNED,
  IN p_property_slot TINYINT UNSIGNED,
  IN p_amount INT UNSIGNED,
  IN p_inventory_slot TINYINT UNSIGNED,
  IN p_merge TINYINT UNSIGNED
)
proc: BEGIN
  DECLARE v_found TINYINT DEFAULT 1;
  DECLARE v_owner_id INT UNSIGNED DEFAULT NULL;
  DECLARE v_storage_item VARCHAR(32) DEFAULT '';
  DECLARE v_storage_amount INT UNSIGNED DEFAULT 0;
  DECLARE v_storage_metadata VARCHAR(128) DEFAULT '';
  DECLARE v_inventory_item VARCHAR(32) DEFAULT '';
  DECLARE v_inventory_amount INT UNSIGNED DEFAULT 0;
  DECLARE v_inventory_metadata VARCHAR(128) DEFAULT '';
  DECLARE EXIT HANDLER FOR SQLEXCEPTION
  BEGIN
    ROLLBACK;
    SELECT 0 AS success;
  END;
  DECLARE CONTINUE HANDLER FOR NOT FOUND SET v_found = 0;

  START TRANSACTION;

  SELECT `owner_char_id` INTO v_owner_id
    FROM `vrp_properties`
    WHERE `id` = p_property_id
    FOR UPDATE;
  IF v_found = 0 OR v_owner_id <> p_character_id THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Property ownership mismatch';
  END IF;

  SET v_found = 1;
  SELECT `item_name`, `amount`, `metadata`
    INTO v_storage_item, v_storage_amount, v_storage_metadata
    FROM `vrp_property_storage`
    WHERE `property_id` = p_property_id AND `slot` = p_property_slot
    FOR UPDATE;
  IF v_found = 0 OR p_amount = 0 OR v_storage_amount < p_amount THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Property item unavailable';
  END IF;

  SET v_found = 1;
  SELECT `item_name`, `amount`, `metadata`
    INTO v_inventory_item, v_inventory_amount, v_inventory_metadata
    FROM `vrp_character_inventory`
    WHERE `character_id` = p_character_id AND `slot` = p_inventory_slot
    FOR UPDATE;

  IF p_merge = 1 THEN
    IF v_found = 0 OR v_inventory_item <> v_storage_item
      OR v_inventory_metadata <> v_storage_metadata
      OR v_inventory_amount > 2147483647 - p_amount THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Inventory stack changed';
    END IF;
    UPDATE `vrp_character_inventory`
      SET `amount` = `amount` + p_amount
      WHERE `character_id` = p_character_id AND `slot` = p_inventory_slot;
  ELSE
    IF v_found = 1 THEN
      SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Inventory slot is occupied';
    END IF;
    INSERT INTO `vrp_character_inventory`
      (`character_id`, `slot`, `item_name`, `amount`, `metadata`)
      VALUES (p_character_id, p_inventory_slot, v_storage_item, p_amount, v_storage_metadata);
  END IF;

  IF v_storage_amount = p_amount THEN
    DELETE FROM `vrp_property_storage`
      WHERE `property_id` = p_property_id AND `slot` = p_property_slot;
  ELSE
    UPDATE `vrp_property_storage`
      SET `amount` = `amount` - p_amount
      WHERE `property_id` = p_property_id AND `slot` = p_property_slot;
  END IF;

  COMMIT;
  SELECT 1 AS success;
END$$
DELIMITER ;

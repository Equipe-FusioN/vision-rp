CREATE TABLE IF NOT EXISTS `vrp_accounts` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `username` VARCHAR(24) NOT NULL,
  `password_hash` VARCHAR(64) NOT NULL,
  `email` VARCHAR(128) DEFAULT '',
  `admin_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `vip_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `is_banned` TINYINT(1) NOT NULL DEFAULT 0,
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
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_char_name` (`name`),
  KEY `idx_account_id` (`account_id`),
  CONSTRAINT `fk_char_account` FOREIGN KEY (`account_id`) REFERENCES `vrp_accounts` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_character_metadata` (
  `character_id` INT UNSIGNED NOT NULL,
  `meta_key` VARCHAR(32) NOT NULL,
  `meta_value` VARCHAR(128) NOT NULL,
  PRIMARY KEY (`character_id`, `meta_key`),
  CONSTRAINT `fk_meta_character` FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_logs` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `category` VARCHAR(32) NOT NULL,
  `message` TEXT NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_category` (`category`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

ALTER TABLE `vrp_characters`
  ADD COLUMN `cash` INT NOT NULL DEFAULT 500,
  ADD COLUMN `bank` INT NOT NULL DEFAULT 2500,
  ADD COLUMN `hunger` FLOAT NOT NULL DEFAULT 100.0,
  ADD COLUMN `thirst` FLOAT NOT NULL DEFAULT 100.0,
  ADD COLUMN `stress` FLOAT NOT NULL DEFAULT 0.0;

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
  CONSTRAINT `fk_invoice_char` FOREIGN KEY (`target_char_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_character_inventory` (
  `character_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `item_name` VARCHAR(32) NOT NULL,
  `amount` INT UNSIGNED NOT NULL DEFAULT 1,
  `metadata` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`character_id`, `slot`),
  CONSTRAINT `fk_inv_character` FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

ALTER TABLE `vrp_characters`
  ADD COLUMN `faction_id` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  ADD COLUMN `faction_rank` TINYINT UNSIGNED NOT NULL DEFAULT 0;

CREATE TABLE IF NOT EXISTS `vrp_vehicles` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `owner_char_id` INT UNSIGNED NOT NULL,
  `model` SMALLINT UNSIGNED NOT NULL,
  `plate` VARCHAR(12) NOT NULL,
  `color1` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `color2` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `fuel` FLOAT NOT NULL DEFAULT 100.0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_plate` (`plate`),
  KEY `idx_veh_owner` (`owner_char_id`),
  CONSTRAINT `fk_veh_character` FOREIGN KEY (`owner_char_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_vehicle_trunks` (
  `vehicle_id` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `item_name` VARCHAR(32) NOT NULL,
  `amount` INT UNSIGNED NOT NULL DEFAULT 1,
  `metadata` VARCHAR(128) NOT NULL DEFAULT '',
  PRIMARY KEY (`vehicle_id`, `slot`),
  CONSTRAINT `fk_trunk_vehicle` FOREIGN KEY (`vehicle_id`) REFERENCES `vrp_vehicles` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_properties` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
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
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vrp_phone_contacts` (
  `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `character_id` INT UNSIGNED NOT NULL,
  `contact_name` VARCHAR(32) NOT NULL,
  `contact_number` VARCHAR(16) NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_phone_char` (`character_id`),
  CONSTRAINT `fk_contact_character` FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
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

ALTER TABLE `vrp_characters`
  ADD COLUMN `job_id` TINYINT UNSIGNED NOT NULL DEFAULT 0;

CREATE TABLE IF NOT EXISTS `vrp_character_jobs` (
  `character_id` INT UNSIGNED NOT NULL,
  `job_name` VARCHAR(32) NOT NULL,
  `level` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `xp` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`character_id`, `job_name`),
  CONSTRAINT `fk_job_character` FOREIGN KEY (`character_id`) REFERENCES `vrp_characters` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

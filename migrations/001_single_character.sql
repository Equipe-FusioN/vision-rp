-- Vision RP: migrate from multiple characters to one character per account.
-- BACK UP THE DATABASE BEFORE RUNNING THIS SCRIPT.
-- Run exactly once after the existing schema has been applied.
-- This migration intentionally stops before changing data if any account owns
-- more than one character. Resolve those accounts manually first; no character
-- data is deleted or merged automatically.

DROP PROCEDURE IF EXISTS vrp_assert_single_character_per_account;

DELIMITER //
CREATE PROCEDURE vrp_assert_single_character_per_account()
BEGIN
    IF EXISTS (
        SELECT account_id
        FROM vrp_characters
        GROUP BY account_id
        HAVING COUNT(*) > 1
        LIMIT 1
    ) THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'VRP migration aborted: accounts with multiple characters must be resolved manually';
    END IF;
END//
DELIMITER ;

CALL vrp_assert_single_character_per_account();
DROP PROCEDURE vrp_assert_single_character_per_account;

-- The old unique name constraint can conflict while names are synchronized.
ALTER TABLE vrp_characters DROP INDEX uk_char_name;

-- Make the account username the canonical character name.
UPDATE vrp_characters AS c
INNER JOIN vrp_accounts AS a ON a.id = c.account_id
SET c.name = a.username;

-- Enforce one character per account and preserve globally unique character names.
ALTER TABLE vrp_characters
    DROP INDEX idx_account_id,
    ADD UNIQUE KEY uk_character_account (account_id),
    ADD UNIQUE KEY uk_char_name (name),
    ADD CONSTRAINT fk_character_account_name FOREIGN KEY (name)
        REFERENCES vrp_accounts (username) ON UPDATE CASCADE ON DELETE CASCADE;

#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 2 of the Lab 3
# specifications.

DROP PROCEDURE IF EXISTS sp_pay_raise_kitchener;

DELIMITER //
CREATE PROCEDURE sp_pay_raise_kitchener()
BEGIN
    declare count_salaries_exceeding_threshold INT;
    START TRANSACTION;
        update Employee natural join Department natural join Location
            set salary = salary * 1.03
            where cityName = "Kitchener";
        
        select COUNT(*) into count_salaries_exceeding_threshold
            from Employee natural join Department natural join Location
            where salary > 50000 and cityName = "Kitchener";

        if count_salaries_exceeding_threshold > 0 THEN
            ROLLBACK;
        else
            COMMIT;
        end if;
END //
DELIMITER ;

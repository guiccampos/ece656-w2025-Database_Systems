#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 2 of the Lab 3
# specifications.

DROP PROCEDURE IF EXISTS sp_pay_raise_kitchener;

DELIMITER $$
CREATE PROCEDURE sp_pay_raise_kitchener()
BEGIN

START TRANSACTION;

	-- Verify if there are employees in Kitchener
	SET @v1 := (SELECT COUNT(empID) FROM Employee INNER JOIN Department ON Employee.deptID = Department.deptID INNER JOIN Location ON Location.locID = Department.locID WHERE cityName = 'Kitchener');

    IF (@v1 = 0) THEN
		SELECT 0;
		COMMIT;
    ELSE
            UPDATE Employee INNER JOIN Department ON Employee.deptID = Department.deptID INNER JOIN Location ON Location.locID = Department.locID
            SET salary = salary * 1.03
            WHERE cityName = 'Kitchener';
    END IF;
	
	-- Verify if there are salaries higher than 50K
    SET @v2 := (SELECT COUNT(empID) FROM Employee INNER JOIN Department ON Employee.deptID = Department.deptID INNER JOIN Location ON Location.locID = Department.locID WHERE cityName = 'Kitchener' AND salary > 50000);

	IF  @v2 = 0 THEN 
		SELECT 0;
		COMMIT;
		
	ELSE
		SELECT 1;
		ROLLBACK;
		
	END IF;


END $$
DELIMITER ;

-- CALL sp_pay_raise_kitchener();

#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 1 of the Lab 3
# specifications.

DROP PROCEDURE IF EXISTS sp_pay_raise;

DELIMITER $$
CREATE PROCEDURE sp_pay_raise(in inEmpID int (11), in inPercentageRaise double(4, 2), out errorCode int)
	BEGIN
		
		SET @v1 := (SELECT count(empID) FROM Employee WHERE empID = inEmpID);
		
		IF (inPercentageRaise >= 10.00 OR inPercentageRaise <= 0.00) AND (@v1 = 0) THEN
			SET errorCode = -3;
		ELSEIF (inPercentageRaise < 10.00 OR inPercentageRaise > 0.00) AND (@v1 = 0) THEN
			SET errorCode = -2;
		ELSEIF (inPercentageRaise >= 10.00 OR inPercentageRaise <= 0.00) AND (@v1= 1) THEN
			SET errorCode = -1;
		ELSE
			SET errorCode = 0;
			UPDATE Employee
			SET salary = salary * (1 + (inPercentageRaise/100))
			WHERE Employee.empID = inEmpID;
		END IF;
        SELECT errorCode;
END$$
DELIMITER ;

-- CALL sp_pay_raise (23, 8.00, @errorCode);


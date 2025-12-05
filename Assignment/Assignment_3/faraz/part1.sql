#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 1 of the Lab 3
# specifications.
DROP PROCEDURE IF EXISTS sp_pay_raise;

DELIMITER $$
CREATE PROCEDURE sp_pay_raise(in inEmpID int, in inPercentageRaise double(4, 2), out errorCode int)
BEGIN
	declare empIDExists int;
    select count(*) into empIDExists from Employee where empID = inEmpID;
    
	if (empIDExists = 0) AND (inPercentageRaise <= 0 OR inPercentageRaise >= 10) then 
		set errorCode = -3;
	elseif (empIDExists = 0) AND (inPercentageRaise > 0 AND inPercentageRaise < 10) then 
		set errorCode = -2;
	elseif (empIDExists != 0) AND (inPercentageRaise <= 0 OR inPercentageRaise >= 10) then 
		set errorCode = -1;
	else 
		set errorCode = 0;
        update Employee
		set salary = salary*(1+inPercentageRaise/100)
		where empID = inEmpID;
	end if;
    select errorCode;
END$$
DELIMITER ;

#select * from Employee;
call sp_pay_raise(100, 10, @errorCode);
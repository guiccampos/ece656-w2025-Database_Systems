#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 1 of the Lab 3
# specifications.

DROP PROCEDURE IF EXISTS sp_pay_raise;

DELIMITER $$
CREATE PROCEDURE sp_pay_raise
(IN inEmpID INT, IN inPercentageRaise Double(4,2), OUT errorCode INT)
BEGIN
    if EXISTS (select empID from Employee where empID = inEmpID) then -- If inEmpID exists in Employee
        if (inPercentageRaise > 0 AND inPercentageRaise < 10) then
            update Employee
                set salary = salary * (1 + inPercentageRaise / 100)
                where empID = inEmpID;
            set errorCode = 0; -- If within range (0, 10) AND inEmpID EXISTS
        else
            set errorCode = -1; -- If OUT OF RANGE (0, 10) AND inEmpID EXISTS
        end if;
    else -- If inEmpID DOES NOT exists in Employee
        if (inPercentageRaise > 0 AND inPercentageRaise < 10) then
            set errorCode = -2; -- If within range (0, 10) AND inEmpID does NOT EXISTS
        else
            set errorCode = -3; -- If OUT OF RANGE (0, 10) AND inEmpID does NOT EXISTS
        end if;
    end if;
END$$
DELIMITER ;

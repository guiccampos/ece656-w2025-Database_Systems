SET @errorCode = 0;
SELECT empID, salary from Employee;

-- Case 1: Valid employee ID with a valid raise percentage
CALL sp_pay_raise(23, 5, @errorCode);
SELECT @errorCode AS errorCode, salary FROM Employee WHERE empID = 23; -- 35000 to 36750

-- Case 2: Valid employee ID with a raise percentage of 0
CALL sp_pay_raise(45, 0, @errorCode);
SELECT @errorCode AS errorCode, empID, salary FROM Employee WHERE empID = 45; -- 37000 to 37000

-- Case 3: Valid employee ID with a raise percentage greater than 10
CALL sp_pay_raise(45, 15, @errorCode);
SELECT @errorCode AS errorCode, empID, salary FROM Employee WHERE empID = 45; -- 37000 to 37000

-- Case 4: Invalid employee ID
CALL sp_pay_raise(4, 5, @errorCode);
SELECT @errorCode AS errorCode; -- Expected errorCode: -2

-- Case 5: Valid employee ID with a negative raise percentage
CALL sp_pay_raise(45, -5, @errorCode);
SELECT @errorCode AS errorCode; -- Expected errorCode: -1

-- Case 6: Invalid employee ID and out of range
CALL sp_pay_raise(4, 10.1, @errorCode);
SELECT @errorCode AS errorCode; -- Expected errorCode: -3
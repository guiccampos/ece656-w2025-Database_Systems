#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 2 of the Lab 3
# specifications.

select * from Employee where empID in (45,56,66,77,92);

DROP PROCEDURE IF EXISTS sp_pay_raise_kitchener;

DELIMITER //
CREATE PROCEDURE sp_pay_raise_kitchener()
BEGIN
	declare kitchenerEmpCount int;
    declare salaries50kCount int;
    
	START TRANSACTION;
		select count(*) into kitchenerEmpCount from Employee e
		join Department d on e.deptID = d.deptID
		join Location l on d.locID = l.locID
		where l.cityName = 'Kitchener';
		
		if kitchenerEmpCount = 0 then
			select 0;
			commit;
		else
			update Employee e
            join Department d on e.deptID = d.deptID
			join Location l on d.locID = l.locID
			set e.salary = e.salary * 1.03
			where l.cityName = 'Kitchener';
		end if;

		select count(*) into salaries50kCount from Employee e
		join Department d on e.deptID = d.deptID
		join Location l on d.locID = l.locID
		where l.cityName = 'Kitchener' and e.salary > 50000;
		
		if salaries50kCount = 0 then 
			select 0;
			commit;
		else
			select 1;
			rollback;
		end if;
END //
DELIMITER ;

call sp_pay_raise_kitchener();
---- 1b
SELECT job as 'job', COUNT(job) as 'count'
FROM Employee
GROUP BY job
ORDER BY job ASC;

---- 1e
SELECT deptID
FROM Employee
WHERE job ='engineer'
GROUP BY deptID
HAVING COUNT(job) =
(
	SELECT MAX(engineer_count)
	FROM
	(
		SELECT deptID, COUNT(job) as 'engineer_count'
		FROM Employee
		WHERE job ='engineer'
		GROUP BY deptID
	) AS engineer_count_by_dept
);


---- 1g
SELECT empID
FROM
	(
	SELECT empID, salary, RANK() OVER w AS 'kth'
	FROM Employee
	WINDOW w AS (ORDER BY salary DESC)
	) AS Subquery
WHERE kth = 2
;
---- 2a
SELECT Employee.empName AS 'empName', Employee.empID AS 'empID'
FROM Employee
WHERE Employee.empID
NOT IN
(
	SELECT Employee.empID AS 'empID'
	FROM Employee INNER JOIN Assigned
	ON Employee.empID = Assigned.empID
);
---- 2e
WITH Salary_Sum_ AS
(
	SELECT Assigned.projID, SUM(Employee.salary) AS 'total_salary'
	FROM Employee LEFT JOIN Assigned
	ON Employee.empID = Assigned.empID
	GROUP BY Assigned.projID
)

SELECT Project.projID, Salary_Sum_.total_salary
FROM Project RIGHT JOIN Salary_Sum_ 
ON Salary_Sum_.projID = Project.projID
;
---- 3a
update Employee E
join Assigned A on A.empID=E.empID
join Project P on P.projID=A.projID
set E.salary = E.salary*1.1
where P.title='compiler';


---- 3b
update Employee E
join Department D on D.deptID=E.deptID
set E.salary = 
case 
	when D.location = 'Waterloo' then E.salary*1.08
	when E.job = 'janitor' then E.salary*1.05
	else E.salary
end;


---- 3c
alter table Employee
add column shift varchar(5) null;


---- 3d
with AssignedEmpIDs as (
	select empID from Assigned
)
update Employee E
set E.shift = 
case
	when E.empID not in (select empID from AssignedEmpIDs) then 'N.A.'
	when E.empID in (select empID from AssignedEmpIDs) and E.empID % 2 = 0 then 'DAY'
	when E.empID in (select empID from AssignedEmpIDs) and E.empID % 2 <> 0 then 'NIGHT'
    else E.shift
end;
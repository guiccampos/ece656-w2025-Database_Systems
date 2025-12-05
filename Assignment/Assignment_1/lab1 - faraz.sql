---- 1b
select job , count(job) as count from Employee 
group by job
order by job asc;


---- 1e
with MaxEngCount as (
	select deptID, COUNT(*) as eng_count from Employee
	where job = 'engineer'
	group by deptID
    order by eng_count desc limit 1
)
select deptID
from MaxEngCount
where eng_count = (select max(eng_count) from MaxEngCount);


---- 1g
with HighestSalary as (
	select empID as e1, salary as s1 from Employee
	order by s1 desc limit 1
),
SecondSalary as (
	select E.empID, E.salary as s2 from Employee E, HighestSalary HS
	where E.salary < HS.s1
    order by E.salary desc limit 1
)
select empID, salary from Employee
where salary=(select s2 from SecondSalary);

#Online solution for getting Nth highest value(s)
select empID, salary from Employee E1 where 
 (2 - 1) = (select count(distinct(salary)) 
            from Employee E2 
            where E2.salary > E1.salary);


---- 2a
select E.empName, E.empID from Employee E
where E.empID not in (select empID from Assigned);


---- 2e
select P.projID as projID, SUM(E.salary) as projectSalary from Project P
join Assigned A on P.projID=A.projID
right join Employee E on A.empID=E.empID
group by P.projID;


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
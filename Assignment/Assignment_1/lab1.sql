---- 1b
select job , count(job) as count from Employee 
group by job
order by job asc;

---- 1e
select deptID
from Employee
where job='engineer'
group by deptID
having count(empID)=(
	select max(ENG_COUNT) from (
		select deptID, count(empID) as ENG_COUNT
		from Employee
		where job='engineer'
		group by deptID
	) as MAX_ENG_COUNT
);

---- 1g
select empID
from
	(
	select empID, salary, rank() over w as 'kth'
	from Employee
	WINDOW w as (order by salary desc)
	) as Subquery
where kth = 2;


---- 2a
select E.empName, E.empID from Employee E
where E.empID not in (select empID from Assigned);


---- 2e
select P.projID, sum(salary) as projectSalary
from Project P
left join Assigned A on P.projID = A.projID
right join Employee E on A.empID = E.empID
group by P.projID

union
 
select P.projID, coalesce(sum(salary), 0) as projectSalary
from Project P
left join Assigned A on P.projID = A.projID
left join Employee E on A.empID = E.empID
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
update Employee E
set E.shift = 
case
	when E.empID in (select empID from Assigned) then
		case 
			when E.empID % 2 = 0 then 'DAY'
			else 'NIGHT'
		end
    else 'N.A.'
end;

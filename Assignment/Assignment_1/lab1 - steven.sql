---- 1b
select job as job, count(job) as count
from Employee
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
from Employee
where salary=(
	select max(salary)
    from Employee
    where salary < (
		select max(salary)
        from Employee
	)
);


---- 2a
select empName, E.empID
from Employee E left join Assigned A on E.empID = A.empID
where projID IS NULL;

---- 2e
select P.projID, sum(salary) as projectSalary
from Project P
left join Assigned A on P.projID = A.projID
right join Employee E on A.empID = E.empID
group by P.projID

union

select P.projID, sum(salary) as projectSalary
from Project P
left join Assigned A on P.projID = A.projID
left join Employee E on A.empID = E.empID
group by P.projID;


---- 3a
update Employee natural join Assigned natural join Project
	set salary = salary *1.1
    where title='compiler';


---- 3b
update Employee natural join Department
	set salary = salary *
		(case
            when location = 'Waterloo' then 1.08
            when job = 'janitor' then 1.05
            else 1
		end);
     
     
---- 3c
alter table Employee
	add shift VARCHAR(5) null;
    
    
---- 3d
update Employee left join Assigned on Employee.empID = Assigned.empID
	set shift =
		(case
			when projID is not null then (
					case
						when Employee.empID % 2 = 0 then 'DAY'
                        else 'NIGHT'
					end
			)
            else 'N.A.'
		end);

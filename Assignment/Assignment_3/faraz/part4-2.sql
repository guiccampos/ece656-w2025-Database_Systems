#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 4-2 of the Lab 3
# specifications.

use yelp_db_small;

show indexes from user_data;
show indexes from review;
show indexes from business;

select count(*) from user_data; # lower count
select count(*) from review; # higher count (probably better for indexing)

# Time without index = 6.609s, 6.687s, 6.609s, 6.766s, 6.547s

# Single key indexes
drop index idxU_UserID on user_data;
create index idxU_UserID on user_data(user_id); # 3.422s, 3.469s, 3.531s, 3.547s, 3.594s
drop index idxR_UserID on review;
create index idxR_UserID on review(user_id); # 3.266s, 3.343s, 3.343s, 3.281s, 3.578s ---BEST performing
drop index idxB_BusinessID on business;
create index idxB_BusinessID on business(business_id); # 5.906s, 5.718s

# Composite Indexes
drop index idxU_UNID on user_data;
create index idxU_UNID on user_data(user_id, name); # 3.282s, 3.485s, 3.360s, 3.547s, 3.375s

explain format=tree select u.name as name, r.review_id as review_id, b.name as business_name from user_data u
join review r on r.user_id = u.user_id
join business b on b.business_id=r.business_id
where u.user_id='KGYM_D6JOkjwnzslWO0QHg';

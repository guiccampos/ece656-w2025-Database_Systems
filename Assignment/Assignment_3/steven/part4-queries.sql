select count(review_id) as count
from Review
where date between '2014-05-01' and '2014-05-31';

select U.name as name, review_id, B.name as business_name
from User_data U
    left join Review R on U.user_id=R.user_id
    left join Business B on R.business_id=B.business_id
where U.user_id="KGYM_D6JOkjwnzslWO0QHg";
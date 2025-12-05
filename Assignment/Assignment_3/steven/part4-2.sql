#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 4-2 of the Lab 3
# specifications.

# use yelp_db_small;
# ...
# DROP INDEX ...
# CREATE INDEX ...
# ...
# ALTER TABLE Review DROP INDEX idx_R_user_id;


use yelp_db_small;
DROP INDEX idx_R_user_id;
CREATE INDEX idx_R_user_id ON Review(user_id);

select U.name as name, review_id, B.name as business_name
from User_data U
    left join Review R on U.user_id=R.user_id
    left join Business B on R.business_id=B.business_id
where U.user_id="KGYM_D6JOkjwnzslWO0QHg";
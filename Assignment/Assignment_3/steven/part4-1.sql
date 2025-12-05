#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 4-1 of the Lab 3
# specifications.

# use yelp_db_small;
# ...
# DROP INDEX ...
# CREATE INDEX ...
# ...

use yelp_db_small;
DROP INDEX idx_R_date;
CREATE INDEX idx_R_date ON Review(date);

select count(review_id) as count
from Review
where date between '2014-05-01' and '2014-05-31';
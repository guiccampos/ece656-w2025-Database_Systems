#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 4-1 of the Lab 3
# specifications.

use yelp_db_small;

drop index idxReviewDate on Review;
create index idxReviewDate on Review(date);

select count(*) as count from Review
where date between '2014-05-01 00:00:00' and '2014-05-31 23:59:59';

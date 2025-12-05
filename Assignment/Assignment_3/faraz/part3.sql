use yelp_db_small;
show tables;
describe user_data;
describe business;
describe review;

# Part a
select user_id, review_count from user_data
where name = 'Shila';

# Part b
select business_id, name, review_count from business
where review_count = (select max(review_count) as max_count from business);

# Part c
select user_id, avg(review_count) as average_reviews from user_data
group by user_id;

# Part d
with avg_stars as 
(
	select user_id, avg(stars) as avg_stars_computed from review
	group by user_id
)
select count(*) as no_of_users from user_data u
join avg_stars avgs on avgs.user_id=u.user_id
where abs(u.average_stars - avgs.avg_stars_computed) > 0.5;

# Part e
select 
(
	select count(*) from user_data 
	where review_count > 10
)/count(*) as fraction 
from user_data;

# Part f
select r.user_id, avg(char_length(r.text)) as avg_review_chars from review r
join user_data u on u.user_id = r.user_id
where u.review_count > 10
group by r.user_id;

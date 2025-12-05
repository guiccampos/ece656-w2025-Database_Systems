#
# Database Systems - Lab 3
#
#
# Modify this file to achieve the requirements listed in Part 4-2 of the Lab 3
# specifications.

# use yelp_db_small;
# ...
# DROP INDEX ...
# CREATE INDEX ...
# ...

DROP INDEX idx on review;
CREATE INDEX idx on review(user_id);


SELECT user_data.name AS name,  review.review_id AS review_id, business.name AS business_name
FROM business INNER JOIN review
	on Review.business_id = Business.business_id
    INNER JOIN user_data
    on user_data.user_id = Review.user_id
WHERE user_data.user_id = 'KGYM_D6JOkjwnzslWO0QHg';
#
# Database Systems - Lab 3
#
4.281
# Modify this file to achieve the requirements listed in Part 4-2 of the Lab 3
# specifications.

# use yelp_db_small;
# ...
# DROP INDEX ...
# CREATE INDEX ...
# ...

select count(*) from user_data; # 668300
select count(*) from review; 	# 1048543
select count(*) from business;	# 188593

# Times without indexes: 8.859s, 8.812s, 9.688s, 8.797s, 9.109s

# CREATE INDEX idx on user_data(user_id); : 5.422s, 5.375s, 5.203s,  5.218s, 5.421s 
# CREATE INDEX idx on review(user_id); : 4.313s, 4.500s, 4.515s, 4.282s, 4.281s
# CREATE INDEX idx on review(business_id, user_id); : 7.047s, 6.359s, 6.343s, 6.812s, 6.578s
# CREATE INDEX idx on business(business_id); : 8.484s, 8.500s, 8.094s, 7.797s, 8.140s
# CREATE INDEX idx on user_data(user_id, name); : 5.297s, 5.281s, 5.344s, 5.235s, 5.141s 


SELECT user_data.name AS name,  review.review_id AS review_id, business.name AS business_name
FROM business INNER JOIN review
	on Review.business_id = Business.business_id
    INNER JOIN user_data
    on user_data.user_id = Review.user_id
WHERE user_data.user_id = 'KGYM_D6JOkjwnzslWO0QHg';






###########################
# Times without indexes: 9.172s, 9.047s, 8.703s, 9.000s, 9.000s

# CREATE INDEX idx on user_data(user_id); : 5.172s, 5.453s, 5.531s, 5.344s, 5.438s 
# CREATE INDEX idx on review(user_id); : 4.406s, 4.328s, 4.641s, 4.625s, 5.109s
# CREATE INDEX idx on review(business_id, user_id); : 7.344s, 6.594s, 6.531s, 6.703s, 6.969s
# CREATE INDEX idx on business(business_id); :
# CREATE INDEX idx on user_data(user_id, name); :  


SELECT user_data.name AS name,  review.review_id AS review_id, business.name AS business_name
FROM user_data INNER JOIN review
	on user_data.user_id = Review.user_id
    INNER JOIN business
    on Review.business_id = Business.business_id
WHERE user_data.user_id = 'KGYM_D6JOkjwnzslWO0QHg';
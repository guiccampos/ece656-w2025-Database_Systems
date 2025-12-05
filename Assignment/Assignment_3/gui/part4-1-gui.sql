#
# Database Systems - Lab 3
#

# Modify this file to achieve the requirements listed in Part 4-1 of the Lab 3
# specifications.

DROP INDEX idxDate on Review;
CREATE INDEX idxDate on Review(date);

SELECT count(*) as count 
FROM Review
WHERE date > '2014-04-30 23:59:59' AND date < '2014-06-01 00:00:00';


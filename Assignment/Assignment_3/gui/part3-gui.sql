-- A) What is the id and review count of the user whose name is 'Shila'?
SELECT user_id, review_count
FROM user_data
WHERE name = 'Shila';

-- B) Which business received the greatest number of reviews? (provide the business id, business name, and review count)
SELECT business_id, name, review_count
FROM business 
WHERE review_count = 
(
	SELECT MAX(review_count)
	FROM business
);

-- C) Find the average number of reviews per user across all users in the database
SELECT user_id, AVG(review_count)
FROM user_data
GROUP BY user_id;

-- D)

-- E) What fraction of users have written more than 10 reviews?
SELECT
(
	SELECT COUNT(*)
	FROM user_data
	WHERE review_count > 10
) / COUNT(*) AS Percentage
FROM user_data;

-- F) For each user who wrote more than 10 reviews, what is the average number of characters of these reviews?
SELECT AVG(char_length(text))
FROM review
WHERE review.user_id IN 
(
	SELECT user_data.user_id
	FROM user_data
	WHERE review_count > 10
);

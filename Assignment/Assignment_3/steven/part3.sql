-- (a) What is the id and review count of the user whose name is ‘Shila’?
select user_id, review_count, name from User_data where name = "Shila";

-- (b) Which business received the greatest number of reviews? (provide the business id, business name, and review count)
select business_id, name, review_count
    from Business
    where review_count = (
        select MAX(review_count) from Business
    );

-- (c) Find the average number of reviews per user across all users in the database.
select avg(review_count) from User_data;

-- (d) The average rating written by a user can be determined in two ways:
        -- 1 By directly reading from the Users table “average stars” column
        -- 2 By computing an average of the ratings issued by a user for businesses reviewed
    -- For how many users do these two quantities differ by more than 0.5?
select count(*)
    from User_data U
    left join (
        select user_id, avg(stars) as average_stars
        from Review
        group by user_id   
    ) R on U.user_id = R.user_id
    where abs(U.average_stars - R.average_stars) > 0.5;

-- (e) What fraction of users have written more than 10 reviews?
select (
    select count(*)
    from User_data
    where user_id in (
        select user_id
        from Review
        group by user_id
        having count(*) > 10
)) * 1.0 / count(*) as fraction
from User_data;

-- (f) For each user who wrote more than 10 reviews, what is the average number of characters of these reviews?
select user_id, avg(length(text)) as average_review_length
from Review R
where user_id in (
    select user_id
    from Review
    group by user_id
    having count(review_id) > 10
)
group by user_id;
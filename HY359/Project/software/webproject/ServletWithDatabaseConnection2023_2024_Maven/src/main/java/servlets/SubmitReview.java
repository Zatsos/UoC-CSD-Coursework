package servlets;

import database.tables.EditBookingsTable;
import database.tables.EditReviewsTable;
import mainClasses.Review;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

import java.io.IOException;
import java.sql.SQLException;

public class SubmitReview extends HttpServlet {
    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        int ownerId = Integer.parseInt(request.getParameter("owner_id"));
        int keeperId = Integer.parseInt(request.getParameter("keeper_id"));
        String reviewText = request.getParameter("reviewText");
        String reviewScore = request.getParameter("reviewScore");
        EditBookingsTable bookingsTable = new EditBookingsTable();

//        System.out.println(ownerId+ " " +keeperId + " " +reviewText + " " + reviewScore);
        try {
            if (bookingsTable.hasCompletedBookings(ownerId, keeperId)) {
                Review review = new Review();
                review.setOwner_id(ownerId);
                review.setKeeper_id(keeperId);
                review.setReviewText(reviewText);
                review.setReviewScore(reviewScore);
                EditReviewsTable reviewsTable = new EditReviewsTable();
                reviewsTable.createNewReview(review);

                response.setStatus(200);
                response.getWriter().write("Review submitted successfully.");
            } else {
                response.setStatus(403);
                response.getWriter().write("Review cannot be submitted. No completed bookings found.");
            }
        } catch (ClassNotFoundException | SQLException e) {
            e.printStackTrace(response.getWriter()); // Provide detailed log in response for debugging
            response.setStatus(500);
            response.getWriter().write("An error occurred while submitting the review.");
        }
    }
}
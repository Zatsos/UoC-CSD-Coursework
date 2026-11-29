package servlets;
import com.google.gson.Gson;
import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import database.tables.EditBookingsTable;
import database.tables.EditPetKeepersTable;
import database.tables.EditReviewsTable;
import mainClasses.PetKeeper;
import mainClasses.Review;
import java.io.IOException;
import java.sql.SQLException;
import java.util.ArrayList;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

public class SecondaryInfoPK extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session = request.getSession();
        String keeperUsername = session.getAttribute("loggedIn").toString();
        PetKeeper keeper;
        try {
            keeper = new EditPetKeepersTable().getPetKeeperByUsername(keeperUsername);
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
        if(keeper==null){
            response.setStatus(HttpServletResponse.SC_BAD_REQUEST);
            return;
        }


        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        // Get the keeper ID from the session or request
        EditBookingsTable editBookingsTable = new EditBookingsTable();
        EditReviewsTable editReviewsTable = new EditReviewsTable();
        JsonObject jsonResponse = new JsonObject();
        JsonArray reviewsJsonArray = new JsonArray();
        Gson gson = new Gson();
        try {
            // Get total number of bookings
            int totalBookings = new EditBookingsTable().countFBookings(keeperUsername);
            jsonResponse.addProperty("totalBookings", totalBookings);
            // Get total hosting days
            int totalHostingDays = new EditBookingsTable().totalDaysHost(keeperUsername);
            jsonResponse.addProperty("totalHostingDays", totalHostingDays);
            // Get all reviews for keeper
            ArrayList<Review> reviews = new EditReviewsTable().getAllReviewsForKeeper(keeperUsername);
            for (Review review : reviews) {
                JsonObject reviewJsonObject = gson.toJsonTree(review).getAsJsonObject();
                reviewsJsonArray.add(reviewJsonObject);
            }
            jsonResponse.add("reviews", reviewsJsonArray);
            jsonResponse.add("reviews", reviewsJsonArray);

        } catch (SQLException | ClassNotFoundException e) {
            // Handle exceptions properly
            e.printStackTrace();
            response.setStatus(HttpServletResponse.SC_INTERNAL_SERVER_ERROR);
            jsonResponse.addProperty("error", "There was a problem retrieving the keeper information.");
        }

        response.getWriter().write(jsonResponse.toString());
    }
    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
    }
}
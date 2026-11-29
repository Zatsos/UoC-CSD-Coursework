/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */
package database.tables;
import com.google.gson.Gson;
import database.DB_Connection;
import java.sql.Connection;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.util.ArrayList;
import java.util.logging.Level;
import java.util.logging.Logger;
import mainClasses.Review;
import com.google.gson.Gson;
import mainClasses.Booking;
import database.DB_Connection;

import java.sql.*;
import java.util.ArrayList;
import java.util.logging.Level;
import java.util.logging.Logger;

/**
 *
 * @author micha
 */
public class EditReviewsTable {

    
     public void addReviewFromJSON(String json) throws ClassNotFoundException{
         Review msg=jsonToReview(json);
         createNewReview(msg);
    }
    
      public Review jsonToReview(String json) {
        Gson gson = new Gson();
        Review msg = gson.fromJson(json, Review.class);
        return msg;
    }
     
    public String reviewToJSON(Review msg) {
        Gson gson = new Gson();

        String json = gson.toJson(msg, Review.class);
        return json;
    }

   
    
    
     public ArrayList<Review> databaseTokeeperReviews(String keeper_id) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        ArrayList<Review> revs=new ArrayList<Review>();
        ResultSet rs;
        try {
            rs = stmt.executeQuery("SELECT * FROM reviews where keeper_id='"+keeper_id+"'");
            while (rs.next()) {
                String json = DB_Connection.getResultsToJSON(rs);
                Gson gson = new Gson();
                Review rev = gson.fromJson(json, Review.class);
                revs.add(rev);
            }
            return revs;

        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }


    public void createReviewTable() throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        String sql = "CREATE TABLE reviews "
                + "(review_id INTEGER not NULL AUTO_INCREMENT, "
                + "owner_id INTEGER not null,"
                + "keeper_id INTEGER not null,"
                + "reviewText VARCHAR(2000) not null,"
                + "reviewScore INTEGER not null,"
                + "FOREIGN KEY (owner_id) REFERENCES petowners(owner_id), "
                + "FOREIGN KEY (keeper_id) REFERENCES petkeepers(keeper_id), "
                + "PRIMARY KEY ( review_id ))";
        stmt.execute(sql);
        stmt.close();
        con.close();

    }

    /**
     * Establish a database connection and add in the database.
     *
     * @throws ClassNotFoundException
     */
    public void createNewReview(Review rev) throws ClassNotFoundException {
        try (Connection con = DB_Connection.getConnection();
             PreparedStatement pstmt = con.prepareStatement(
                     "INSERT INTO reviews (owner_id, keeper_id, reviewText, reviewScore) VALUES (?, ?, ?, ?)")) {
            pstmt.setInt(1, rev.getOwner_id());
            pstmt.setInt(2, rev.getKeeper_id());
            pstmt.setString(3, rev.getReviewText());
            pstmt.setString(4, rev.getReviewScore()); // Change this if the data type is not String

            pstmt.executeUpdate();
            System.out.println("# The review was successfully added in the database.");
        } catch (SQLException ex) {
            Logger.getLogger(EditPetsTable.class.getName()).log(Level.SEVERE, null, ex);
            try {
                throw ex;
            } catch (SQLException e) {
                throw new RuntimeException(e);
            }
        }
    }

    public void deleteReviewsByKeeperId(String keeperId) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        try {
            String sql = "DELETE FROM reviews WHERE keeper_id = '" + keeperId + "'";
            stmt.executeUpdate(sql);
        } finally {
            if (stmt != null) stmt.close();
            con.close();
        }
    }

    public void deleteReviewsByOwnerId(String ownerId) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        try {
            String sql = "DELETE FROM reviews WHERE keeper_id = '" + ownerId + "'";
            stmt.executeUpdate(sql);
        } finally {
            if (stmt != null) stmt.close();
            con.close();
        }
    }

    public ArrayList<Review> getAllReviewsForKeeper(String username) throws SQLException, ClassNotFoundException {
        String id = new EditPetKeepersTable().getKeeperIdByUsername(username);
        ArrayList<Review> reviews = new ArrayList<>();
        Connection con = DB_Connection.getConnection();
        PreparedStatement pstmt = null;
        ResultSet rs = null;
        try {
            String query = "SELECT * FROM reviews WHERE keeper_id = ?";
            pstmt = con.prepareStatement(query);
            pstmt.setInt(1, Integer.parseInt(id));
            rs = pstmt.executeQuery();
            while (rs.next()) {
                Review review = new Review();
                review.setReview_id(rs.getInt("review_id"));
                review.setOwner_id(rs.getInt("owner_id"));
                review.setKeeper_id(rs.getInt("keeper_id"));
                review.setReviewText(rs.getString("reviewText"));
                review.setReviewScore(rs.getString("reviewScore"));
                reviews.add(review);
            }
        } catch (SQLException e) {
            e.printStackTrace();
        } finally {
            if (rs != null) rs.close();
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }

        return reviews;
    }
}

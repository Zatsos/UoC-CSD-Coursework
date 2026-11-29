/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */
package database.tables;

import com.google.gson.Gson;
import mainClasses.Booking;
import database.DB_Connection;
import mainClasses.PetKeeper;

import java.sql.*;
import java.util.ArrayList;
import java.util.logging.Level;
import java.util.logging.Logger;

/**
 *
 * @author Mike
 */
public class EditBookingsTable {

    public void addBookingFromJSON(String json) throws ClassNotFoundException {
        Booking r = jsonToBooking(json);
        createNewBooking(r);
    }

    public Booking databaseToBooking(int id) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        ResultSet rs;
        try {
            rs = stmt.executeQuery("SELECT * FROM bookings WHERE booking_id= '" + id + "'");
            rs.next();
            String json = DB_Connection.getResultsToJSON(rs);
            Gson gson = new Gson();
            Booking bt = gson.fromJson(json, Booking.class);
            return bt;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }

    public Booking jsonToBooking(String json) {
        Gson gson = new Gson();
        Booking r = gson.fromJson(json, Booking.class);
        return r;
    }

    public String bookingToJSON(Booking r) {
        Gson gson = new Gson();

        String json = gson.toJson(r, Booking.class);
        return json;
    }

    public void updateBooking(int bookingID,  String status) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        String updateQuery = "UPDATE bookings SET status='"+status+"' WHERE booking_id= '"+bookingID+"'";
        stmt.executeUpdate(updateQuery);
        stmt.close();
        con.close();
    }

    public void createBookingTable() throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        String sql = "CREATE TABLE bookings "
                + "(booking_id INTEGER not NULL AUTO_INCREMENT, "
                + " owner_id INTEGER not NULL, "
                + "  pet_id VARCHAR(10) not NULL, "
                + " keeper_id INTEGER not NULL, "
                + " fromdate DATE not NULL, "
                + " todate DATE not NULL, "
                + " status VARCHAR(15) not NULL, "
                + " price INTEGER not NULL, "
                + "FOREIGN KEY (owner_id) REFERENCES petowners(owner_id), "
                + "FOREIGN KEY (pet_id) REFERENCES pets(pet_id), "
                + "FOREIGN KEY (keeper_id) REFERENCES petkeepers(keeper_id), "
                + " PRIMARY KEY (booking_id))";
        stmt.execute(sql);
        stmt.close();
        con.close();

    }

    /**
     * Establish a database connection and add in the database.
     *
     * @throws ClassNotFoundException
     */
    public void createNewBooking(Booking bor) throws ClassNotFoundException {
        try {
            Connection con = DB_Connection.getConnection();

            Statement stmt = con.createStatement();

            String insertQuery = "INSERT INTO "
                    + " bookings (owner_id,pet_id,keeper_id,fromDate,toDate,status,price)"
                    + " VALUES ("
                    + "'" + bor.getOwner_id() + "',"
                    + "'" + bor.getPet_id() + "',"
                     + "'" + bor.getKeeper_id()+ "',"
                    + "'" + bor.getFromDate() + "',"
                    + "'" + bor.getToDate() + "',"
                    + "'" + bor.getStatus() + "',"
                     + "'" + bor.getPrice() + "'"
                    + ")";
            //stmt.execute(table);

            stmt.executeUpdate(insertQuery);
            System.out.println("# The booking was successfully added in the database.");

            /* Get the member id from the database and set it to the member */
            stmt.close();

        } catch (SQLException ex) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, null, ex);
        }
    }

    public void deleteBookingsByKeeperId(String keeperId) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        PreparedStatement pstmt = null;

        try {
            String deleteQuery = "DELETE FROM bookings WHERE keeper_id = ?";
            pstmt = con.prepareStatement(deleteQuery);
            pstmt.setString(1, keeperId);

            pstmt.executeUpdate();
        } catch (SQLException e) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, "Error occurred during booking deletion: " + e.getMessage(), e);
            throw e;
        } finally {
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }
    }


    public double[] calculateEarnings() throws SQLException, ClassNotFoundException {
        double totalEarnings = 0.0;
        double earningsByKeepers = 0.0;
        double earningsByApp = 0.0;
        String query = "SELECT SUM(price) as total FROM bookings WHERE status = 'finished'";
        try (Connection con = DB_Connection.getConnection();
             PreparedStatement pstmt = con.prepareStatement(query);
             ResultSet rs = pstmt.executeQuery()) {

            if (rs.next()) {
                totalEarnings = rs.getDouble("total");
                earningsByKeepers = totalEarnings * 0.85;
                earningsByApp = totalEarnings * 0.15;
            }
        } catch (SQLException e) {
            System.err.println("Error occurred during calculateEarnings: " + e.getMessage());
            throw e;
        }
        return new double[]{earningsByKeepers, earningsByApp};
    }

    public ArrayList<Integer> getBookingIdsByKeeperId(String keeperId) throws SQLException, ClassNotFoundException {
        ArrayList<Integer> bookingIds = new ArrayList<>();
        Connection con = null;
        PreparedStatement pstmt = null;
        ResultSet rs = null;

        try {
            con = DB_Connection.getConnection();
            String query = "SELECT booking_id FROM bookings WHERE keeper_id = ?";
            pstmt = con.prepareStatement(query);
            pstmt.setString(1, keeperId);

            rs = pstmt.executeQuery();
            while (rs.next()) {
                bookingIds.add(rs.getInt("booking_id"));
            }
        } catch (SQLException e) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, "Error occurred during query: " + e.getMessage(), e);
            throw e;
        } finally {
            if (rs != null) rs.close();
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }

        return bookingIds;
    }

    public ArrayList<Integer> getBookingIdsByOwnerId(String ownerId) throws SQLException, ClassNotFoundException {
        ArrayList<Integer> bookingIds = new ArrayList<>();
        Connection con = null;
        PreparedStatement pstmt = null;
        ResultSet rs = null;

        try {
            con = DB_Connection.getConnection();
            String query = "SELECT booking_id FROM bookings WHERE owner_id = ?";
            pstmt = con.prepareStatement(query);
            pstmt.setString(1, ownerId);

            rs = pstmt.executeQuery();
            while (rs.next()) {
                bookingIds.add(rs.getInt("booking_id"));
            }
        } catch (SQLException e) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, "Error occurred during query: " + e.getMessage(), e);
            throw e;
        } finally {
            if (rs != null) rs.close();
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }

        return bookingIds;
    }

    public void deleteBookingsByPetId(String petId) throws SQLException, ClassNotFoundException {
        Connection con = null;
        PreparedStatement pstmt = null;

        try {
            con = DB_Connection.getConnection();
            String deleteQuery = "DELETE FROM bookings WHERE pet_id = ?";
            pstmt = con.prepareStatement(deleteQuery);
            pstmt.setString(1, petId);

            pstmt.executeUpdate();
        } catch (SQLException e) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, "Error occurred during booking deletion: " + e.getMessage(), e);
            throw e;
        } finally {
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }
    }
    public int countFBookings(String username) throws SQLException , ClassNotFoundException{
        Connection con = DB_Connection.getConnection();
        String id = new EditPetKeepersTable().getKeeperIdByUsername(username);
        String query = "SELECT COUNT(*) FROM bookings WHERE keeper_id = ? AND status = 'finished'";
        try (PreparedStatement pstmt = con.prepareStatement(query)) {
            pstmt.setInt(1, Integer.parseInt(id));
            try (ResultSet rs = pstmt.executeQuery()) {
                if (rs.next()) {
                    return rs.getInt(1);
                }
            }
        }
        return 0;
    }
    public int totalDaysHost(String username) throws SQLException , ClassNotFoundException{
        String id = new EditPetKeepersTable().getKeeperIdByUsername(username);
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        int totalDays = 0;
        try {
            String query = "SELECT DATEDIFF(todate, fromdate) as duration FROM bookings WHERE keeper_id = " + id + " AND status = 'finished'";
            ResultSet rs = stmt.executeQuery(query);
            while (rs.next()) {
                totalDays += rs.getInt("duration");
            }
        } catch (SQLException e) {
            // Handle exceptions
            e.printStackTrace();
        } finally {
            if (stmt != null) stmt.close();
            if (con != null) con.close();
        }

        return totalDays;
    }
    public boolean hasCompletedBookings(int ownerId, int keeperId) throws SQLException, ClassNotFoundException {
        try (Connection con = DB_Connection.getConnection();
             PreparedStatement pstmt = con.prepareStatement("SELECT * FROM bookings WHERE owner_id = ? AND keeper_id = ? AND status = 'finished'")) {
            pstmt.setInt(1, ownerId);
            pstmt.setInt(2, keeperId);
            try (ResultSet rs = pstmt.executeQuery()) {
                return rs.next();
            }
        } catch (SQLException e) {
            e.printStackTrace();
            throw e;
        }
    }

    public String getBookingIdByUserId(int userId, int KeeperOrOwner,String bookingStatus) throws SQLException {
        Connection con = null;
        PreparedStatement pstmt = null;
        ResultSet rs = null;
        String bookingId = null;
        String query = null;

        try {
            con = DB_Connection.getConnection();
            if(KeeperOrOwner == 201) {
                query = "SELECT booking_id FROM bookings WHERE keeper_id = ? AND status = " +  "'" + bookingStatus +"'";
            } else if(KeeperOrOwner == 202) {
                query = "SELECT booking_id FROM bookings WHERE owner_id = ? AND status = " +  "'" + bookingStatus +"'";
            }

            if(query != null) {
                pstmt = con.prepareStatement(query);
                pstmt.setInt(1, userId);

                rs = pstmt.executeQuery();
                if(rs.next()) {
                    bookingId = rs.getString("booking_id");
                }
            }
        } catch (SQLException | ClassNotFoundException e) {
            Logger.getLogger(EditBookingsTable.class.getName()).log(Level.SEVERE, null, e);
        } finally {
            if(rs != null) rs.close();
            if(pstmt != null) pstmt.close();
            if(con != null) con.close();
        }
        return bookingId;
    }
}

/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */
package database.tables;

import com.google.gson.Gson;
import mainClasses.PetKeeper;
import database.DB_Connection;

import java.sql.*;
import java.util.ArrayList;
import java.util.logging.Level;
import java.util.logging.Logger;

/**
 *
 * @author Mike
 */
public class EditPetKeepersTable {


 
    public void addPetKeeperFromJSON(String json) throws ClassNotFoundException{
         PetKeeper user=jsonToPetKeeper(json);
         addNewPetKeeper(user);
    }
    
     public PetKeeper jsonToPetKeeper(String json){
         Gson gson = new Gson();

        PetKeeper user = gson.fromJson(json, PetKeeper.class);
        return user;
    }
    
    public String petKeeperToJSON(PetKeeper user){
         Gson gson = new Gson();

        String json = gson.toJson(user, PetKeeper.class);
        return json;
    }


    public void updatePetKeeper(PetKeeper keeper) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        String updateQuery = "UPDATE petkeepers SET "
                + "password = ?, firstname = ?, lastname = ?, birthdate = ?, "
                + "gender = ?, job = ?, country = ?, city = ?, address = ?, "
                + "lat = ?, lon = ?, telephone = ?, personalpage = ?, "
                + "property = ?, propertydescription = ?, catkeeper = ?, dogkeeper = ?, "
                + "catprice = ?, dogprice = ? WHERE username = ?";

        PreparedStatement pstmt = con.prepareStatement(updateQuery);

        pstmt.setString(1, keeper.getPassword());
        pstmt.setString(2, keeper.getFirstname());
        pstmt.setString(3, keeper.getLastname());
        pstmt.setString(4, keeper.getBirthdate());
        pstmt.setString(5, keeper.getGender());
        pstmt.setString(6, keeper.getJob());
        pstmt.setString(7, keeper.getCountry());
        pstmt.setString(8, keeper.getCity());
        pstmt.setString(9, keeper.getAddress());
        pstmt.setDouble(10, keeper.getLat());
        pstmt.setDouble(11, keeper.getLon());
        pstmt.setString(12, keeper.getTelephone());
        pstmt.setString(13, keeper.getPersonalpage());
        pstmt.setString(14, keeper.getProperty());
        pstmt.setString(15, keeper.getPropertydescription());
        pstmt.setString(16, keeper.getCatkeeper());
        pstmt.setString(17, keeper.getDogkeeper());
        pstmt.setInt(18, keeper.getCatprice());
        pstmt.setInt(19, keeper.getDogprice());
        pstmt.setString(20, keeper.getUsername());

        pstmt.executeUpdate();
        pstmt.close();
        con.close();
    }

    public void printPetKeeperDetails(String username, String password) throws SQLException, ClassNotFoundException{
         Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        ResultSet rs;
        try {
            rs = stmt.executeQuery("SELECT * FROM petkeepers WHERE username = '" + username + "' AND password='"+password+"'");
            while (rs.next()) {
                System.out.println("===Result===");
                DB_Connection.printResults(rs);
            }

        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
    }
    
    public PetKeeper databaseToPetKeepers(String username, String password) throws SQLException, ClassNotFoundException{
         Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        ResultSet rs;
        try {
            rs = stmt.executeQuery("SELECT * FROM petkeepers WHERE username = '" + username + "' AND password='"+password+"'");
            rs.next();
            String json=DB_Connection.getResultsToJSON(rs);
            Gson gson = new Gson();
            PetKeeper user = gson.fromJson(json, PetKeeper.class);
            return user;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }
    

    
     public ArrayList<PetKeeper> getAvailableKeepers(String type) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        ArrayList<PetKeeper> keepers = new ArrayList<PetKeeper>();
        ResultSet rs = null;
        try {
            if("all".equals(type))     
            rs = stmt.executeQuery("SELECT * FROM `petKeepers` WHERE  `petKeepers`.`keeper_id` not in (select keeper_id "
                 + "from `bookings` where `status`='requested' or  `status`='accepted')\n" +"");
            else if ("catKeepers".equals(type))
                 rs = stmt.executeQuery("SELECT *, catPrice FROM `petKeepers` WHERE `catkeeper`='true' AND `keeper_id` NOT IN (SELECT keeper_id FROM `bookings` WHERE `status`='requested' OR `status`='accepted')");
             else if ("dogKeepers".equals(type))
                 rs = stmt.executeQuery("SELECT *, dogPrice FROM `petKeepers` WHERE `dogkeeper`='true' AND `keeper_id` NOT IN (SELECT keeper_id FROM `bookings` WHERE `status`='requested' OR `status`='accepted')");
        
           
            while (rs.next()) {
                String json = DB_Connection.getResultsToJSON(rs);
                Gson gson = new Gson();
                PetKeeper keeper = gson.fromJson(json, PetKeeper.class);
                keepers.add(keeper);
            }
            return keepers;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }

    public ArrayList<PetKeeper> getAvailableKeepersWithLocation(String type) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        ArrayList<PetKeeper> keepers = new ArrayList<PetKeeper>();
        ResultSet rs = null;
        try {
            if("all".equals(type)) {
                rs = stmt.executeQuery("SELECT *, latitude, longitude FROM `petKeepers` WHERE `keeper_id` NOT IN (SELECT keeper_id FROM `bookings` WHERE `status`='requested' OR `status`='accepted')");
            } else if ("catKeepers".equals(type)) {
                rs = stmt.executeQuery("SELECT *, catPrice, latitude, longitude FROM `petKeepers` WHERE `catkeeper`='true' AND `keeper_id` NOT IN (SELECT keeper_id FROM `bookings` WHERE `status`='requested' OR `status`='accepted')");
            } else if ("dogKeepers".equals(type)) {
                rs = stmt.executeQuery("SELECT *, dogPrice, latitude, longitude FROM `petKeepers` WHERE `dogkeeper`='true' AND `keeper_id` NOT IN (SELECT keeper_id FROM `bookings` WHERE `status`='requested' OR `status`='accepted')");
            }
            while (rs.next()) {
                String json = DB_Connection.getResultsToJSON(rs);
                Gson gson = new Gson();
                PetKeeper keeper = gson.fromJson(json, PetKeeper.class);
                keepers.add(keeper);
            }
            return keepers;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
            return null;
        } finally {
            // Close resources
            if (rs != null) rs.close();
            if (stmt != null) stmt.close();
            if (con != null) con.close();
        }
    }
    
    public ArrayList<PetKeeper> getKeepers(String type) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();
        ArrayList<PetKeeper> keepers = new ArrayList<PetKeeper>();
        ResultSet rs = null;
        try {
            if("catkeeper".equals(type))
                 rs = stmt.executeQuery("SELECT * FROM petkeepers WHERE catkeeper= '" + "true" + "'");
            else if ("dogkeeper".equals(type))
                  rs = stmt.executeQuery("SELECT * FROM petkeepers WHERE dogkeeper= '" + "true" + "'");
            else
                rs = stmt.executeQuery("SELECT * FROM petkeepers");
           
            while (rs.next()) {
                String json = DB_Connection.getResultsToJSON(rs);
                Gson gson = new Gson();
                PetKeeper keeper = gson.fromJson(json, PetKeeper.class);
                keepers.add(keeper);
            }
            return keepers;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }
    
    
    public String databasePetKeeperToJSON(String username, String password) throws SQLException, ClassNotFoundException{
         Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        ResultSet rs;
        try {
            rs = stmt.executeQuery("SELECT * FROM petkeepers WHERE username = '" + username + "' AND password='"+password+"'");
            rs.next();
            String json=DB_Connection.getResultsToJSON(rs);
            return json;
        } catch (Exception e) {
            System.err.println("Got an exception! ");
            System.err.println(e.getMessage());
        }
        return null;
    }


     public void createPetKeepersTable() throws SQLException, ClassNotFoundException {

        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        String query = "CREATE TABLE petkeepers "
                + "(keeper_id INTEGER not NULL AUTO_INCREMENT, "
                + "    username VARCHAR(30) not null unique,"
                + "    email VARCHAR(50) not null unique,	"
                + "    password VARCHAR(32) not null,"
                + "    firstname VARCHAR(30) not null,"
                + "    lastname VARCHAR(30) not null,"
                + "    birthdate DATE not null,"
                + "    gender  VARCHAR (7) not null,"
                + "    country VARCHAR(30) not null,"
                + "    city VARCHAR(50) not null,"
                + "    address VARCHAR(50) not null,"
                + "    personalpage VARCHAR(200) not null,"
                + "    job VARCHAR(200) not null,"
                + "    telephone VARCHAR(14),"
                + "    lat DOUBLE,"
                + "    lon DOUBLE,"
                + "    property VARCHAR(10) not null,"
                + "    propertydescription VARCHAR(200),"
                + "    catkeeper VARCHAR(10) not null,"
                + "    dogkeeper VARCHAR(10) not null,"
                + "    catprice INTEGER,"
                + "    dogprice INTEGER,"
                + " PRIMARY KEY (keeper_id))";
        stmt.execute(query);
        stmt.close();
    }
    
    
    /**
     * Establish a database connection and add in the database.
     *
     * @throws ClassNotFoundException
     */
    public void addNewPetKeeper(PetKeeper user) throws ClassNotFoundException {
        try {
            Connection con = DB_Connection.getConnection();

            Statement stmt = con.createStatement();

            String insertQuery = "INSERT INTO "
                    + " petkeepers (username,email,password,firstname,lastname,birthdate,gender,country,city,address,personalpage,"
                    + "job,telephone,lat,lon,property,propertydescription,catkeeper,dogkeeper,catprice,dogprice)"
                    + " VALUES ("
                    + "'" + user.getUsername() + "',"
                    + "'" + user.getEmail() + "',"
                    + "'" + user.getPassword() + "',"
                    + "'" + user.getFirstname() + "',"
                    + "'" + user.getLastname() + "',"
                    + "'" + user.getBirthdate() + "',"
                    + "'" + user.getGender() + "',"
                    + "'" + user.getCountry() + "',"
                    + "'" + user.getCity() + "',"
                    + "'" + user.getAddress() + "',"
                    + "'" + user.getPersonalpage() + "',"
                     + "'" + user.getJob() + "',"
                    + "'" + user.getTelephone() + "',"
                    + "'" + user.getLat() + "',"
                    + "'" + user.getLon() + "',"
                    + "'" + user.getProperty() + "',"
                    + "'" + user.getPropertydescription()+ "',"
                    + "'" + user.getCatkeeper() + "',"
                    + "'" + user.getDogkeeper() + "',"
                    + "'" + user.getCatprice() + "',"
                    + "'" + user.getDogprice() + "'"
                    + ")";
            //stmt.execute(table);
            System.out.println(insertQuery);
            stmt.executeUpdate(insertQuery);
            System.out.println("# The pet owner was successfully added in the database.");

            /* Get the member id from the database and set it to the member */
            stmt.close();

        } catch (SQLException ex) {
            Logger.getLogger(EditPetKeepersTable.class.getName()).log(Level.SEVERE, null, ex);
        }
    }

    public String getPassword(String username) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        String query = "SELECT password FROM petkeepers WHERE username = '" + username + "'";
        ResultSet rs = stmt.executeQuery(query);

        // Check if the username exists and retrieve the password
        if (rs.next()) {
            String password = rs.getString("password");
            stmt.close();
            return password;
        }

        stmt.close();
        return null; // or any appropriate response
    }

    public PetKeeper getPetKeeperByUsername(String username) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        String query = "SELECT * FROM petkeepers WHERE username = '" + username + "'";
        ResultSet rs = stmt.executeQuery(query);

        // Check if the username exists and retrieve the user data
        if (rs.next()) {
            String json = DB_Connection.getResultsToJSON(rs);
            Gson gson = new Gson();
            PetKeeper keeper = gson.fromJson(json, PetKeeper.class);
            stmt.close();
            return keeper;
        }

        stmt.close();
        return null; // or any appropriate response
    }

    public void deletePetKeeperByUsername(String username) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        try {
            String deleteQuery = "DELETE FROM petkeepers WHERE username = ?";
            PreparedStatement pstmt = con.prepareStatement(deleteQuery);
            pstmt.setString(1, username);
            pstmt.executeUpdate();
        } catch (SQLException e) {
            System.err.println("Error occurred during deletion: " + e.getMessage());
            throw e;
        } finally {
            if (con != null) con.close();
        }
    }

    public String getKeeperIdByUsername(String username) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        PreparedStatement pstmt = null;
        ResultSet rs = null;
        String keeperId = null;

        try {
            String query = "SELECT keeper_id FROM petkeepers WHERE username = ?";
            pstmt = con.prepareStatement(query);
            pstmt.setString(1, username);

            rs = pstmt.executeQuery();
            if (rs.next()) {
                keeperId = rs.getString("keeper_id");
            }
        } catch (SQLException e) {
            System.err.println("Error occurred during the query: " + e.getMessage());
            throw e;
        } finally {
            if (rs != null) rs.close();
            if (pstmt != null) pstmt.close();
            if (con != null) con.close();
        }

        return keeperId;
    }

    public int countPetKeepers() throws SQLException, ClassNotFoundException {
        int count = 0;
        String query = "SELECT COUNT(*) FROM petkeepers";

        try (Connection con = DB_Connection.getConnection();
             Statement stmt = con.createStatement();
             ResultSet rs = stmt.executeQuery(query)) {

            if (rs.next()) {
                count = rs.getInt(1);
            }
        } catch (SQLException e) {
            System.err.println("Error occurred during countPetKeepers: " + e.getMessage());
            throw e;
        }
        return count;
    }

    public PetKeeper getPetKeeperById(int keeper_id) throws SQLException, ClassNotFoundException {
        Connection con = DB_Connection.getConnection();
        Statement stmt = con.createStatement();

        String query = "SELECT * FROM petkeepers WHERE keeper_id = '" + keeper_id + "'";
        ResultSet rs = stmt.executeQuery(query);

        // Check if the username exists and retrieve the user data
        if (rs.next()) {
            String json = DB_Connection.getResultsToJSON(rs);
            Gson gson = new Gson();
            PetKeeper keeper = gson.fromJson(json, PetKeeper.class);
            stmt.close();
            return keeper;
        }

        stmt.close();
        return null; // or any appropriate response
    }

}
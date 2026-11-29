package servlets;

import com.google.gson.Gson;
import com.google.gson.JsonObject;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.sql.SQLException;

import database.tables.EditBookingsTable;
import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;
import mainClasses.PetOwner;

public class BookingIdParse extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String username = request.getParameter("username");
        String bookingStatusShouldBe = request.getParameter("status");

        EditPetKeepersTable keepersTable = new EditPetKeepersTable();
        EditPetOwnersTable ownersTable = new EditPetOwnersTable();
        EditBookingsTable bookingsTable = new EditBookingsTable();
        int userId;
        int status;

        try {
            String keeperId = keepersTable.getKeeperIdByUsername(username);
            if(keeperId != null) {
                userId = Integer.parseInt(keeperId);
                status = 201; // 201 status code for PetKeeper
            } else {
                String ownerId = ownersTable.getOwnerIdByUsername(username);
                if(ownerId != null) {
                    userId = Integer.parseInt(ownerId);
                    status = 202; // 202 status code for PetOwner
                } else {
                    response.setStatus(403);
                    return;
                }
            }

//            System.out.println(userId+" "+status+" "+bookingStatusShouldBe);
            String bookingId = bookingsTable.getBookingIdByUserId(userId, status,bookingStatusShouldBe);
            if (bookingId != null) {
                response.setContentType("application/json");
                response.setCharacterEncoding("UTF-8");
                response.setStatus(status);
                JsonObject jsonResponse = new JsonObject();
                jsonResponse.addProperty("booking_id", bookingId);
//                System.out.println(bookingId);
                response.getWriter().write(jsonResponse.toString());
            } else {
                response.setStatus(204);
            }
        } catch (SQLException | ClassNotFoundException e) {
            e.printStackTrace();
            response.setStatus(500);
        }
    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }
}
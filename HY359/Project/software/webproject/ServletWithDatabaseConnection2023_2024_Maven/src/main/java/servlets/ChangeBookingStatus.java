package servlets;

import database.tables.EditBookingsTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import mainClasses.Booking;
import mainClasses.Pet;
import mainClasses.PetOwner;

import java.io.BufferedReader;
import java.io.IOException;
import java.sql.SQLException;

public class ChangeBookingStatus extends HttpServlet {

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String bookingId = request.getParameter("bookingId");
        String status = request.getParameter("status");

        EditBookingsTable bookingsTable = new EditBookingsTable();
        try {
            bookingsTable.updateBooking(Integer.parseInt(bookingId),status);
            response.setStatus(200);
        } catch (SQLException | ClassNotFoundException e) {
            response.setStatus(403);
            throw new RuntimeException(e);
        }
    }

    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }

}
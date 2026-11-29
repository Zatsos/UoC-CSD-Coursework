package servlets;
import database.tables.EditBookingsTable;
import database.tables.EditPetKeepersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import mainClasses.Booking;
import mainClasses.PetKeeper;
import org.json.JSONObject;

import java.io.IOException;
@WebServlet
public class BookingDetails extends HttpServlet {
        protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
                int bookingId = Integer.parseInt(request.getParameter("bookingId"));
                try {
                        EditBookingsTable bookingsTable = new EditBookingsTable();
                        Booking booking = bookingsTable.databaseToBooking(bookingId);
                        if (booking != null) {
                                int ownerId = booking.getOwner_id();
                                int keeperId = booking.getKeeper_id();
                                JSONObject jsonResponse = new JSONObject();
                                jsonResponse.put("ownerId", ownerId);
                                jsonResponse.put("keeperId", keeperId);
                                PetKeeper keeper = new EditPetKeepersTable().getPetKeeperById(keeperId);
                                jsonResponse.put("keeperFirstName",keeper.getFirstname());
                                jsonResponse.put("keeperLastName",keeper.getLastname());
                                response.setContentType("application/json");
                                response.getWriter().write(jsonResponse.toString());
//                                System.out.println(jsonResponse);
                        } else {
                                response.setStatus(403);
                                response.getWriter().write("Booking not found");
                        }
                } catch (Exception e) {
                        e.printStackTrace();
                        response.setStatus(500);
                        response.getWriter().write("Internal server error");
                }
        }
}
package servlets;

import database.tables.*;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.*;
import mainClasses.PetKeeper;
import mainClasses.PetOwner;

import java.io.IOException;
import java.sql.SQLException;
import java.util.ArrayList;

public class deleteUser extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }
    protected void doDelete(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException{
        String username = request.getParameter("username");
        System.out.println(username);
        try {
            if (isPetKeeper(username)) {
                String keeperId = new EditPetKeepersTable().getKeeperIdByUsername(username);

                EditMessagesTable messagesTable = new EditMessagesTable();
                ArrayList<Integer> bookingIds = new EditBookingsTable().getBookingIdsByKeeperId(keeperId);
                for (Integer bookingId : bookingIds) {
                    messagesTable.deleteMessagesByBookingId(bookingId);
                }

                new EditReviewsTable().deleteReviewsByKeeperId(keeperId);

                new EditBookingsTable().deleteBookingsByKeeperId(keeperId);

                new EditPetKeepersTable().deletePetKeeperByUsername(username);
            } else if (isPetOwner(username)) {
                String ownerId = new EditPetOwnersTable().getOwnerIdByUsername(username);
                ArrayList<String> petIds = new EditPetsTable().getPetIdsByOwnerId(ownerId);
                EditBookingsTable bookingsTable = new EditBookingsTable();

                EditMessagesTable messagesTable = new EditMessagesTable();
                ArrayList<Integer> bookingIds = bookingsTable.getBookingIdsByOwnerId(ownerId);
                for (Integer bookingId : bookingIds) {
                    messagesTable.deleteMessagesByBookingId(bookingId);
                }

                new EditReviewsTable().deleteReviewsByOwnerId(ownerId);

                for (String petId : petIds) {
                    bookingsTable.deleteBookingsByPetId(petId);
                }

                new EditPetsTable().deletePetsByOwnerId(ownerId);

                new EditPetOwnersTable().deletePetOwnerByUsername(username);
            } else {
                // User not found
                response.setStatus(403);
                return;
            }

            response.setStatus(200);
        } catch (Exception e) {
            e.printStackTrace();
            response.setStatus(500);
            response.getWriter().write("An error occurred while deleting the user");
        }
    }

    private boolean isPetKeeper(String username) throws SQLException, ClassNotFoundException {
        EditPetKeepersTable editPetKeepersTable = new EditPetKeepersTable();
        PetKeeper petKeeper = editPetKeepersTable.getPetKeeperByUsername(username);
        return petKeeper != null;
    }

    private boolean isPetOwner(String username) throws SQLException, ClassNotFoundException {
        EditPetOwnersTable editPetOwnersTable = new EditPetOwnersTable();
        PetOwner petOwner = editPetOwnersTable.getPetOwnerByUsername(username);
        return petOwner != null;
    }
}
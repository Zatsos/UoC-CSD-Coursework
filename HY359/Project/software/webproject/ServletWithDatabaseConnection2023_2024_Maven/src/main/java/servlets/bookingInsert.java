package servlets;


import com.google.gson.Gson;
import com.google.gson.JsonObject;
import database.tables.EditBookingsTable;
import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import database.tables.EditPetsTable;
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
import java.time.LocalDate;
import java.time.temporal.ChronoUnit;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

public class bookingInsert extends HttpServlet {

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        try{
        StringBuilder buffer = new StringBuilder();
        BufferedReader reader = request.getReader();
        String line;
        while ((line = reader.readLine()) != null) {
            buffer.append(line);
        }
        String requestData = buffer.toString();

        Gson gson = new Gson();
        JsonObject jsonObject = gson.fromJson(requestData, JsonObject.class);

        String userUsername = jsonObject.get("userUsername").getAsString();
        String keeperUsername = jsonObject.get("keeperUsername").getAsString();
        String keeperCharge = jsonObject.get("keeperCharge").getAsString();
        String currentDate = jsonObject.get("currentDate").getAsString();
        String finalDate = jsonObject.get("finalDate").getAsString();


        EditBookingsTable bookingsTable = new EditBookingsTable();
        Booking booking = new Booking();
        Pet pet;
        int ownerId;
        int keeperId;
        try {
            keeperId= Integer.parseInt(new EditPetKeepersTable().getKeeperIdByUsername(keeperUsername));
            ownerId= Integer.parseInt(new EditPetOwnersTable().getOwnerIdByUsername(userUsername));
            pet = new EditPetsTable().petOfOwner(String.valueOf(ownerId));
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }

        booking.setPrice(calculateFinalPrice(currentDate,finalDate,keeperCharge));
        booking.setKeeper_id(keeperId);
        booking.setOwner_id(ownerId);
        booking.setStatus("requested");
        booking.setPet_id(pet.getPet_id());
        booking.setFromDate(currentDate);
        booking.setToDate(finalDate);
        try {
            bookingsTable.createNewBooking(booking);
            response.setStatus(200);
        } catch (ClassNotFoundException e) {
            response.setStatus(403);
            throw new RuntimeException(e);
        }
        } catch (Exception e) {
            e.printStackTrace();
            response.sendError(500, "An error occurred: " + e.getMessage());
        }
    }

    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        String bookingId = request.getParameter("requestedbookingId");

        try {
            EditBookingsTable bookingsTable = new EditBookingsTable();
            Booking requestedBooking = bookingsTable.databaseToBooking(Integer.parseInt(bookingId));

            EditPetOwnersTable petOwnersTable = new EditPetOwnersTable();
            PetOwner petOwner = petOwnersTable.getPetOwnerById(requestedBooking.getOwner_id());

            EditPetsTable petsTable = new EditPetsTable();
            Pet pet = petsTable.petOfOwner(String.valueOf(requestedBooking.getOwner_id()));

            Map<String, Object> responseData = new HashMap<>();
            responseData.put("booking", requestedBooking);
            responseData.put("petOwner", petOwner);
            responseData.put("pet", pet);

            String jsonResponse = new Gson().toJson(responseData);
            response.getWriter().write(jsonResponse);
            response.setStatus(200);
        } catch (ClassNotFoundException | SQLException e) {
            e.printStackTrace();
            response.setStatus(403);
            response.getWriter().write("An error occurred while retrieving requested booking.");
        }
    }


    public int calculateFinalPrice(String currentDate, String finalDate, String keeperCharge){
        LocalDate start = LocalDate.parse(currentDate);
        LocalDate end = LocalDate.parse(finalDate);

        long daysBetween = ChronoUnit.DAYS.between(start, end);

        int chargePerDay = Integer.parseInt(keeperCharge);

        return (int) (daysBetween * chargePerDay);
    }

}
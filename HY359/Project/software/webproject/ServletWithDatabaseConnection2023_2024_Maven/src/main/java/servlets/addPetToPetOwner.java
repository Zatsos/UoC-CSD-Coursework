package servlets;

import com.google.gson.Gson;
import com.google.gson.JsonObject;
import database.tables.EditPetOwnersTable;
import database.tables.EditPetsTable;
import mainClasses.Pet;
import mainClasses.PetKeeper;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.sql.SQLException;

import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;
import mainClasses.PetOwner;

public class addPetToPetOwner extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session=request.getSession();

        Pet pet;
        EditPetsTable table = new EditPetsTable();
        try {
            pet = table.petOfOwner(new EditPetOwnersTable().getOwnerIdByUsername(session.getAttribute("loggedIn").toString()));
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
        if(pet!=null){
            response.getWriter().write(table.petToJSON(pet));
            response.setStatus(200);
//            System.out.println(pet.getPhoto());
            return;
        }
        response.setStatus(403);
    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session=request.getSession();
        String ownerId;
        try {
            ownerId= new EditPetOwnersTable().getOwnerIdByUsername(session.getAttribute("loggedIn").toString());
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }

        StringBuilder sb = new StringBuilder();
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(request.getInputStream()))) {
            String line;
            while ((line = reader.readLine()) != null) {
                sb.append(line);
            }
        } catch (Exception e) {
            throw new IOException("Error reading JSON request string");
        }

        String jsonPetData = sb.toString();

        try {
            JsonObject petJson = new Gson().fromJson(jsonPetData, JsonObject.class);
            petJson.addProperty("owner_id", ownerId);

            EditPetsTable petsTable = new EditPetsTable();
            petsTable.addPetFromJSON(petJson.toString());
            response.setStatus(200);
        } catch (Exception e) {
            response.setStatus(500);
        }
    }
}
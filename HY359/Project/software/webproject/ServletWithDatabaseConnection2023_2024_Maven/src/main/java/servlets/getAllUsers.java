package servlets;

import com.google.gson.Gson;
import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import mainClasses.PetKeeper;
import mainClasses.PetOwner;

import java.io.IOException;
import java.io.PrintWriter;
import java.sql.SQLException;
import java.util.ArrayList;
import java.util.List;

@WebServlet(name = "getAllUsers", value = "/getAllUsers")
public class getAllUsers extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        EditPetKeepersTable petKeepersTable = new EditPetKeepersTable();
        EditPetOwnersTable petOwnersTable = new EditPetOwnersTable();
        List<Object> allUsers = new ArrayList<>();
        try (PrintWriter out = response.getWriter()) {
            List<PetKeeper> petKeepers = petKeepersTable.getKeepers(null); // Assuming "all" will get all pet keepers, adjust if needed
            allUsers.addAll(petKeepers);

            List<PetOwner> petOwners = petOwnersTable.getAllPetOwners();
            allUsers.addAll(petOwners);

            Gson gson = new Gson();
            String json = gson.toJson(allUsers);
            out.print(json);
            System.out.println(json); //Debugging
        } catch (SQLException | ClassNotFoundException e) {
            e.printStackTrace();
            response.sendError(HttpServletResponse.SC_INTERNAL_SERVER_ERROR, "Server error while retrieving users.");
        }
    }
    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }
}
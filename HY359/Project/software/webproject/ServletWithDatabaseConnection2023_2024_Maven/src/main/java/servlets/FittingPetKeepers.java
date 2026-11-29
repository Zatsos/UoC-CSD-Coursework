package servlets;
import database.tables.EditPetKeepersTable;
import mainClasses.PetKeeper;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

import java.io.IOException;
import java.sql.SQLException;
import java.util.ArrayList;
import com.google.gson.Gson;

public class FittingPetKeepers extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        String petType = request.getParameter("petType");
        if ("cat".equals(petType) || "all".equals(petType)) {
            petType = "catKeepers";
        } else if ("dog".equals(petType)) {
            petType = "dogKeepers";
        }
        try {
            EditPetKeepersTable petKeepersTable = new EditPetKeepersTable();
            ArrayList<PetKeeper> availableKeepers = petKeepersTable.getAvailableKeepers(petType);
            String jsonResponse = new Gson().toJson(availableKeepers);
//            System.out.println("JSON Response: " + jsonResponse);
            response.getWriter().write(jsonResponse);
        } catch (ClassNotFoundException | SQLException e) {
            e.printStackTrace();
            response.setStatus(500);
            response.getWriter().write("An error occurred while retrieving available pet keepers.");
        }
    }
}
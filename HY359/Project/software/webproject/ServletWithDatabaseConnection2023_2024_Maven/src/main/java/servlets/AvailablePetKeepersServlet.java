package servlets;

import com.google.gson.Gson;
import database.tables.EditPetKeepersTable;
import mainClasses.PetKeeper;
import java.io.IOException;
import java.util.ArrayList;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.*;
@WebServlet("/AvailablePetKeepers")
public class AvailablePetKeepersServlet extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        EditPetKeepersTable editPetKeepersTable = new EditPetKeepersTable();
        try {
            ArrayList<PetKeeper> availablePetKeepers = editPetKeepersTable.getAvailableKeepers("all");
            String json = new Gson().toJson(availablePetKeepers);
            response.getWriter().write(json);
        } catch (Exception e) {
            e.printStackTrace();
            response.setStatus(500);
        }
    }
}